#!/usr/bin/env python3
"""Mutation test of constant evaluation: breaks the compiler or std2 in one
place at a time and sees whether the tests notice.

Usage: mutate-constexpr.py [--only N[,N...]] [--list] [--keep-going]

For each mutation it changes one piece of the fork's sources, builds the
compiler, runs the tests of constant expressions, and puts the sources back.
A mutation the tests fail on is "caught"; one they pass is "missed", and is a
check the tests don't make. At the end, and if it is interrupted, the
sources are as they were and the compiler is built from them again.

It needs the project layout: the fork in llvm-project/ and its build in
build/llvm-clang, beside this directory's parent. It is a tool for the
compiler's developers; a clone of the tests alone can't run it. Each
mutation costs a build of one or two large files, a few minutes in all.

A mutation is a file, a piece of text that occurs in it once, and what it
becomes. When the source changes so that the text is no longer there, the
script says which and stops before changing anything.
"""

import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.dirname(HERE)
PROJECT = os.path.dirname(TESTS)
FORK = os.path.join(PROJECT, "llvm-project", "clang")
BUILD = os.path.join(PROJECT, "build", "llvm-clang")
EVALUATOR = os.path.join(FORK, "lib", "AST", "ExprConstant.cpp")
STD2 = os.path.join(FORK, "lib", "Headers", "std2", "core.h")

# The tests of constant expressions.
SUITES = [
    "array/slice-constexpr.cpp", "array/slice-constexpr-run.cpp",
    "array/slice-constexpr-pch.cpp", "choice/match-constexpr.cpp",
    "choice/match-constexpr-jumps.cpp", "std2/constexpr.cpp",
    "std2/constexpr-panics.cpp", "std2/constexpr-tables.cpp",
    "std2/unit/constant-algorithms.pass.cpp",
    "std2/unit/constant-interfaces.pass.cpp",
    "std2/unit/constant-values.pass.cpp", "std2/unit/constant-views.pass.cpp",
    "std2/unit/optional.pass.cpp", "std2/unit/string_view-basics.pass.cpp",
    "std2/unit/string_view-search.pass.cpp", "std2/unit/parse.pass.cpp",
]

# (what it breaks, file, the text as it is, the text as broken)
MUTATIONS = [
    ("a slice index equal to the length is allowed", EVALUATOR,
     "Index.getZExtValue() >= Length) {",
     "Index.getZExtValue() > Length) {"),
    ("__slice_pointer may take one element more than there is", EVALUATOR,
     "Count.getZExtValue() > Available) {",
     "Count.getZExtValue() > Available + 1) {"),
    ("a slice of a string literal includes its terminating null", EVALUATOR,
     "      Length = SL->getLength();",
     "      Length = SL->getLength() + 1;"),
    ("a slice of an array is one element longer", EVALUATOR,
     "    return Success(Array, Length);",
     "    return Success(Array, Length + 1);"),
    ("the length of a slice is one more", EVALUATOR,
     "      if (!EvaluateSafeCxxSliceLValue(Sub, Data, Length, Info))\n"
     "        return false;\n      return Success(Length, E);",
     "      if (!EvaluateSafeCxxSliceLValue(Sub, Data, Length, Info))\n"
     "        return false;\n      return Success(Length + 1, E);"),
    ("a slice borrow of a local can be a constant", EVALUATOR,
     "    return CheckLValueConstantExpression(\n        Info, DiagLoc,\n"
     "        Info.Ctx.getPointerType(Info.Ctx.getSafeCxxSliceElementType(Pointee)),\n"
     "        Data, Kind, CheckedTemps);",
     "    return true;"),
    ("a match takes its first arm whatever the arm's test says", EVALUATOR,
     "      if (Arm.Cond && !EvaluateAsBooleanCondition(Arm.Cond, Holds, Info))\n"
     "        return false;\n      if (!Holds)\n        continue;",
     "      if (Arm.Cond && !EvaluateAsBooleanCondition(Arm.Cond, Holds, Info))\n"
     "        return false;"),
    ("a match ignores an arm's guard", EVALUATOR,
     "        if (!EvaluateAsBooleanCondition(Arm.Guard, Holds, Info))\n"
     "          return false;\n        if (!Holds) {",
     "        if (!EvaluateAsBooleanCondition(Arm.Guard, Holds, Info))\n"
     "          return false;\n        if (false) {"),
    ("a concise match is always true", EVALUATOR,
     "      APValue False(Info.Ctx.MakeIntValue(0, M->getType()));",
     "      APValue False(Info.Ctx.MakeIntValue(1, M->getType()));"),
    ("a discarded expression swallows a jump out of a match", EVALUATOR,
     "    if (Info.CurrentCall->PendingJump)\n      return false;\n"
     "    // We don't need the value, but we might have skipped a side effect here.",
     "    // We don't need the value, but we might have skipped a side effect here."),
    ("scopes left by a jump don't run destructors", EVALUATOR,
     "        bool Jumping = Info.CurrentCall->PendingJump != 0;\n"
     "        if (!destroy(Jumping) && Jumping)",
     "        bool Jumping = false;\n        if (!destroy(Jumping) && Jumping)"),
    ("a variable whose initializer jumped is destroyed all the same", EVALUATOR,
     "    if (Info.CurrentCall->PendingJump)\n"
     "      for (Cleanup &C : llvm::reverse(Info.CleanupStack))",
     "    if (false)\n"
     "      for (Cleanup &C : llvm::reverse(Info.CleanupStack))"),
    ("'break' and 'continue' out of a match are a failure, 'return' is not",
     EVALUATOR,
     "  if (ESR == ESR_Failed && Info.CurrentCall->PendingJump) {\n"
     "    ESR = static_cast<EvalStmtResult>(Info.CurrentCall->PendingJump);",
     "  if (ESR == ESR_Failed && Info.CurrentCall->PendingJump == ESR_Returned) {\n"
     "    ESR = static_cast<EvalStmtResult>(Info.CurrentCall->PendingJump);"),
    ("__rel_write writes nothing", EVALUATOR,
     "      return Evaluate(Value, Info, E->getArg(1)) &&\n"
     "             handleAssignment(Info, E, Place, T, Value);",
     "      return Evaluate(Value, Info, E->getArg(1));"),
    ("a loop over an iterator keeps its first item", EVALUATOR,
     "        if (!EvaluateInPlace(*Slot, Info, NextLV, Inc) || !IncScope.destroy())\n"
     "          return ESR_Failed;",
     "        APValue Unused;\n"
     "        if (!Evaluate(Unused, Info, Inc) || !IncScope.destroy())\n"
     "          return ESR_Failed;"),
    ("a phantom data member counts as uninitialized", EVALUATOR,
     "      if (I->isUnnamedBitField() || I->isSafeCxxPhantomData())\n"
     "        continue;",
     "      if (I->isUnnamedBitField())\n        continue;"),
    ("parse at compile time takes one value too many before overflow", STD2,
     "    if (value > static_cast<U>((limit - digit) / 10))\n      overflow = true;",
     "    if (value > static_cast<U>((limit - digit) / 10) + 1)\n      overflow = true;"),
    ("parse at compile time takes '-' for an unsigned type", STD2,
     "    if (!std::is_signed_v<T>) return .err(parse_error::invalid);",
     "    if (false) return .err(parse_error::invalid);"),
    ("UTF-8: the overlong lead bytes C0 and C1 are accepted", STD2,
     "        if (static_cast<unsigned char>(c1) < 0xc2) return idx;",
     "        if (static_cast<unsigned char>(c1) < 0xc0) return idx;"),
    ("UTF-8: surrogates are accepted", STD2,
     "        if (lead == 0xed && second > 0x9f) return idx;",
     "        if (lead == 0xed && second > 0xbf) return idx;"),
    ("UTF-8: code points above U+10FFFF are accepted", STD2,
     "        if (lead == 0xf4 && second > 0x8f) return idx;",
     "        if (lead == 0xf4 && second > 0xbf) return idx;"),
    ("UTF-32: surrogates are accepted", STD2,
     "      if (c1 < 0xd800 || (c1 > 0xdfff && c1 <= 0x10ffff)) {",
     "      if (c1 <= 0x10ffff) {"),
    ("UTF-16: a lone trailing surrogate is accepted", STD2,
     "      if (c1 < 0xd800 || c1 >= 0xe000) {",
     "      if (c1 < 0xd800 || c1 >= 0xdc00) {"),
    ("wide string views that differ compare equal at compile time", STD2,
     "        if (a[i] != b[i]) return false;\n      return true;\n    }",
     "        if (a[i] != b[i]) return true;\n      return true;\n    }"),
    ("slices of different lengths can be equal", STD2,
     "constexpr bool eq_slices(const [T; dyn]^ a, const [T; dyn]^ b) safe {\n"
     "  std::size_t n = (*a)~length;\n  if (n != (*b)~length) return false;",
     "constexpr bool eq_slices(const [T; dyn]^ a, const [T; dyn]^ b) safe {\n"
     "  std::size_t n = (*a)~length;\n  if (false) return false;"),
    ("a panic in a constant expression is not an error", STD2,
     "constexpr inline void panic(\n"
     "  str msg, source_location loc = source_location::current()) noexcept safe\n"
     "{\n  if (std::is_constant_evaluated()) detail::panic_in_constant_expression();",
     "constexpr inline void panic(\n"
     "  str msg, source_location loc = source_location::current()) noexcept safe\n"
     "{\n  if (std::is_constant_evaluated()) return;"),
]


def run(command, log):
    with open(log, "w") as out:
        return subprocess.run(command, stdout=out, stderr=subprocess.STDOUT,
                              cwd=PROJECT).returncode


def build(log):
    return run(["bash", os.path.join(HERE, "build-clang.sh"), "clang"], log) == 0


def tests_pass(log):
    clang = os.path.join(BUILD, "bin", "clang")
    command = ["lit", "-sq", "-j16", "--param", "safecxx=" + clang,
               "--param", "filecheck=" + os.path.join(BUILD, "bin", "FileCheck")]
    command += [os.path.join(TESTS, s) for s in SUITES]
    return run(command, log) == 0


def failing(log):
    names = []
    with open(log, errors="replace") as f:
        for row in f:
            if row.startswith(("FAIL:", "UNRESOLVED:", "TIMEOUT:")) or (
                    row.startswith("  SafeCxx :: ")):
                name = row.split("::", 1)[-1].split(" (")[0].strip()
                if name not in names:
                    names.append(name)
    return names


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--only", help="the numbers of the mutations to try")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--keep-going", action="store_true",
                        help="go on when a mutated compiler doesn't build")
    args = parser.parse_args()

    if args.list:
        for i, (what, path, _, _) in enumerate(MUTATIONS, 1):
            print("%2d  %-14s %s" % (i, os.path.basename(path), what))
        return 0

    chosen = range(1, len(MUTATIONS) + 1)
    if args.only:
        chosen = [int(n) for n in args.only.split(",")]
    originals = {}
    for path in {m[1] for m in MUTATIONS}:
        with open(path, encoding="utf-8") as f:
            originals[path] = f.read()
    stale = [i for i in chosen
             if originals[MUTATIONS[i - 1][1]].count(MUTATIONS[i - 1][2]) != 1]
    if stale:
        for i in stale:
            print("mutation %d no longer applies: its text occurs %d times in %s"
                  % (i, originals[MUTATIONS[i - 1][1]].count(MUTATIONS[i - 1][2]),
                     os.path.basename(MUTATIONS[i - 1][1])))
        return 2

    logs = os.path.join(PROJECT, "build", "mutate-constexpr")
    os.makedirs(logs, exist_ok=True)
    if not tests_pass(os.path.join(logs, "baseline.txt")):
        print("the tests fail before any mutation: %s"
              % ", ".join(failing(os.path.join(logs, "baseline.txt"))))
        return 2

    results = []
    try:
        for i in chosen:
            what, path, old, new = MUTATIONS[i - 1]
            with open(path, "w", encoding="utf-8") as f:
                f.write(originals[path].replace(old, new))
            try:
                if not build(os.path.join(logs, "build-%d.txt" % i)):
                    results.append((i, "did not build", what, []))
                    if not args.keep_going:
                        break
                    continue
                log = os.path.join(logs, "tests-%d.txt" % i)
                caught = not tests_pass(log)
                results.append((i, "caught" if caught else "MISSED", what,
                                failing(log)))
            finally:
                with open(path, "w", encoding="utf-8") as f:
                    f.write(originals[path])
            print("%2d  %-13s %s%s" % (
                results[-1][0], results[-1][1], what,
                "  [%d tests]" % len(results[-1][3]) if results[-1][3] else ""),
                flush=True)
    finally:
        for path, text in originals.items():
            with open(path, "w", encoding="utf-8") as f:
                f.write(text)
        built = build(os.path.join(logs, "build-restored.txt"))
        print("sources restored; compiler %s" % ("rebuilt" if built else
                                                 "DID NOT REBUILD"))

    caught = sum(1 for r in results if r[1] == "caught")
    missed = [r for r in results if r[1] == "MISSED"]
    print("\n%d mutations: %d caught, %d missed, %d did not build"
          % (len(results), caught, len(missed),
             len(results) - caught - len(missed)))
    for i, _, what, _ in missed:
        print("  missed %d: %s" % (i, what))
    return 1 if missed else 0


if __name__ == "__main__":
    sys.exit(main())
