#!/usr/bin/env python3
"""Makes the std2 unit tests check in constant expressions what they can.

Usage: constexpr-both-modes.py --clang CLANG++ [-j N] FILE.pass.cpp ...

A unit test is a set of functions 'void name() safe { CHECK(...); ... }' that
main calls. For each file this:

1. puts 'constexpr' on every function defined at the top level, and takes it
   off the ones the compiler says can't have it;
2. adds 'ALSO_CONSTANT(name);' (Inputs/check.h) for each test function, and takes
   away the ones that aren't constant expressions (a test of a vector, of a
   file, of a counter);
3. takes 'constexpr' off the test functions that lost their assertion.

A failed CHECK calls a function that isn't constexpr, so in a constant
expression it is a compile error at the line of the CHECK. The program still
runs every test as before: the same source is checked both ways.

A file with no test that can run in a constant expression is left as it was.
Running it again on a converted file changes nothing.
"""

import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

MARK = "// The same checks in constant expressions, for the tests that can run in one."
START = re.compile(
    r"^(?!template\b|struct\b|class\b|using\b|namespace\b|constexpr\b|"
    r"static_assert\b|impl\b|choice\b|interface\b|enum\b|extern\b|typedef\b|"
    r"int main\b|return\b|if\b|for\b|while\b)"
    r"[A-Za-z_\[(][^;{}=]*?\b(\w+)\([^;{}]*\)\s*(?:const\s*)?(?:noexcept\s*)?"
    r"(?:safe\s*)?(?:->[^;{}]*)?\{")
TEST = re.compile(r"^void (\w+)\(\)\s*(?:noexcept\s*)?safe\s*\{")


def compile_errors(clang, path, text):
    """[(line, message)] of the errors of compiling text as the file."""
    directory = os.path.dirname(os.path.abspath(path))
    result = subprocess.run(
        [clang, "-std=c++20", "-fsyntax-only", "-ferror-limit=0", "-w",
         "-x", "c++", "-I", directory, "-"],
        input=text, capture_output=True, text=True, cwd=directory)
    errors = []
    for row in result.stderr.splitlines():
        m = re.match(r"<stdin>:(\d+):\d+: (?:fatal )?error: (.*)", row)
        if m:
            errors.append((int(m.group(1)), m.group(2)))
    if result.returncode and not errors:
        errors.append((0, result.stderr.strip()[:200]))
    return errors


def convert(clang, path):
    with open(path, encoding="utf-8") as f:
        original = f.read()
    if MARK in original:
        return path, "already done", 0, 0
    lines = original.split("\n")
    if compile_errors(clang, path, original):
        return path, "does not compile as it is", 0, 0
    main_at = next((i for i, row in enumerate(lines)
                    if re.match(r"int main\b", row)), None)
    if main_at is None:
        return path, "no main", 0, 0

    # The functions defined at the top level, by the line they start on.
    starts = {i: m.group(1) for i, row in enumerate(lines[:main_at])
              if (m := START.match(row))}
    tests = {i: m.group(1) for i, row in enumerate(lines[:main_at])
             if i in starts and (m := TEST.match(row))}
    if not tests:
        return path, "no test functions", 0, 0
    ordered = sorted(starts)

    def holder(line_number):
        """The function a line of the file is in (1-based line), or None."""
        index = line_number - 1
        before = [s for s in ordered if s <= index]
        return before[-1] if before else None

    def build(marked, asserted):
        out = []
        for i, row in enumerate(lines):
            if i == main_at and asserted:
                out.append(MARK)
                out.extend("ALSO_CONSTANT(%s);" % tests[t]
                           for t in sorted(asserted))
                out.append("")
            out.append("constexpr " + row if i in marked else row)
        return "\n".join(out)

    # 1. constexpr wherever the compiler takes it.
    marked = set(starts)
    for _ in range(12):
        errors = compile_errors(clang, path, build(marked, set()))
        if not errors:
            break
        drop = {holder(line) for line, _ in errors} & marked
        if not drop:
            return path, "constexpr: " + errors[0][1][:80], 0, 0
        marked -= drop
    else:
        return path, "constexpr did not settle", 0, 0

    # 2. An assertion for each test that is a constant expression. The
    #    assertions are the lines from main_at + 2 (1-based) on.
    asserted = set(tests) & marked
    for _ in range(12):
        text = build(marked, asserted)
        errors = compile_errors(clang, path, text)
        if not errors:
            break
        order = sorted(asserted)
        first = main_at + 2
        drop = {order[line - first] for line, _ in errors
                if first <= line < first + len(order)}
        if not drop:
            return path, "assertions: " + errors[0][1][:80], 0, 0
        asserted -= drop
    else:
        return path, "assertions did not settle", 0, 0
    if not asserted:
        return path, "nothing runs in a constant expression", 0, len(tests)

    # 3. A test with no assertion has no use for constexpr.
    marked -= set(tests) - asserted
    text = build(marked, asserted)
    errors = compile_errors(clang, path, text)
    if errors:
        return path, "final: " + errors[0][1][:80], 0, len(tests)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)
    return path, "converted", len(asserted), len(tests)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--clang", required=True)
    parser.add_argument("-j", type=int, default=8)
    parser.add_argument("files", nargs="+")
    args = parser.parse_args()
    done = total = 0
    with concurrent.futures.ThreadPoolExecutor(args.j) as pool:
        for path, status, asserted, tests in pool.map(
                lambda p: convert(args.clang, p), args.files):
            done += asserted
            total += tests
            print("%-44s %s%s" % (os.path.basename(path), status,
                                  " (%d of %d tests)" % (asserted, tests)
                                  if tests else ""))
    print("%d tests now also run in a constant expression, of %d in the "
          "files looked at" % (done, total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
