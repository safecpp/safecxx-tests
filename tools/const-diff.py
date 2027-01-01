#!/usr/bin/env python3
"""Differential test of constant evaluation against rustc.

Usage: const-diff.py --clang CLANG [--rustc RUSTC] [--out DIR] [--count N]
                     [--seed N] [--jobs N] [--size N] [--keep]

Writes small random programs twice, as a Rust 'const fn' and as a constexpr
safe function, and has each compiler work out one constant from it. The two
must agree: the same number, or both must refuse, since what ends a program
when it runs (an overflow, a division by zero, an index outside an array) is
an error in a constant in both languages. The number is compared a third
time with what the compiled C++ function gives when it runs.

The programs are of 32-bit integers, arithmetic, comparisons, 'if', bounded
'while' loops with 'break' and 'continue', arrays, a two-alternative choice
with 'match', arms that return or leave a loop, and calls of the functions
above. That is the part of the two languages whose meaning is the same; it
is also the part of the constant evaluator that Safe C++ added to or leans
on hardest.

It prints how many programs agreed on a value, how many agreed on an error
and how many disagreed. A disagreement, and a program that either compiler
refuses for another reason (a fault of this generator), is kept in the
output directory in both languages with both compilers' messages, and makes
the exit status 1.
"""

import argparse
import concurrent.futures
import os
import random
import shutil
import subprocess
import sys

I32_MIN, I32_MAX = -2**31, 2**31 - 1


class Gen:
    """One random program, as a tree that is printed in both languages."""

    def __init__(self, rng, size):
        self.rng = rng
        self.size = size
        self.counter = 0

    def name(self, prefix):
        self.counter += 1
        return "%s%d" % (prefix, self.counter)

    # Expressions are tuples: ("lit", n) ("var", name) ("bin", op, l, r)
    # ("neg", e) ("call", index, l, r) ("index", array, length, e).
    def literal(self):
        r = self.rng.random()
        if r < 0.70:
            return ("lit", self.rng.randint(-9, 9))
        if r < 0.90:
            return ("lit", self.rng.randint(-1000, 1000))
        return ("lit", self.rng.choice([I32_MAX, I32_MIN, I32_MAX - 1, 65536,
                                        -65536, 46341, 2, 1, 0, -1]))

    def expr(self, scope, depth, functions):
        rng = self.rng
        if depth <= 0 or rng.random() < 0.25:
            if scope["ints"] and rng.random() < 0.65:
                return ("var", rng.choice(scope["ints"]))
            return self.literal()
        r = rng.random()
        if r < 0.55:
            op = rng.choice(["+", "+", "-", "-", "*", "/", "%"])
            return ("bin", op, self.expr(scope, depth - 1, functions),
                    self.expr(scope, depth - 1, functions))
        if r < 0.62:
            return ("neg", self.expr(scope, depth - 1, functions))
        if r < 0.80 and functions:
            return ("call", rng.randrange(functions),
                    self.expr(scope, depth - 1, functions),
                    self.expr(scope, depth - 1, functions))
        if r < 0.95 and scope["arrays"]:
            array, length = rng.choice(scope["arrays"])
            index = self.expr(scope, depth - 1, functions)
            # Most indexes are brought into range; the rest may be outside.
            if rng.random() < 0.8:
                index = ("bin", "%", ("bin", "*", index, index), ("lit", length))
            return ("index", array, length, index)
        return self.literal()

    def cond(self, scope, functions):
        rng = self.rng
        test = ("cmp", rng.choice(["<", "<=", ">", ">=", "==", "!="]),
                self.expr(scope, 1, functions), self.expr(scope, 1, functions))
        if rng.random() < 0.2:
            other = ("cmp", rng.choice(["<", "==", "!="]),
                     self.expr(scope, 1, functions), self.expr(scope, 1, functions))
            test = ("logic", rng.choice(["&&", "||"]), test, other)
        return test

    # Statements: ("let", name, e) ("set", name, e) ("array", name, [e...])
    # ("if", c, then, else) ("while", counter, bound, body) ("break",)
    # ("continue",) ("return", e) ("match", name, c, e, arm) where arm is
    # ("value", e), ("return", e), ("break",) or ("continue",).
    def block(self, scope, budget, functions, in_loop):
        rng = self.rng
        scope = {"ints": list(scope["ints"]), "arrays": list(scope["arrays"]),
                 "mutable": list(scope["mutable"])}
        out = []
        for _ in range(rng.randint(1, max(1, budget))):
            r = rng.random()
            if r < 0.30:
                name = self.name("v")
                out.append(("let", name, self.expr(scope, 2, functions)))
                scope["ints"].append(name)
                scope["mutable"].append(name)
            elif r < 0.45 and scope["mutable"]:
                out.append(("set", rng.choice(scope["mutable"]),
                            self.expr(scope, 2, functions)))
            elif r < 0.55:
                name = self.name("a")
                length = rng.randint(2, 5)
                out.append(("array", name,
                            [self.expr(scope, 1, functions) for _ in range(length)]))
                scope["arrays"].append((name, length))
            elif r < 0.70 and budget > 1:
                out.append(("if", self.cond(scope, functions),
                            self.block(scope, budget - 2, functions, in_loop),
                            self.block(scope, budget - 2, functions, in_loop)
                            if rng.random() < 0.5 else []))
            elif r < 0.80 and budget > 1:
                counter = self.name("i")
                inner = {"ints": scope["ints"] + [counter],
                         "arrays": scope["arrays"], "mutable": scope["mutable"]}
                out.append(("while", counter, rng.randint(1, 6),
                            self.block(inner, budget - 2, functions, True)))
            elif r < 0.92:
                name = self.name("m")
                kinds = ["value", "value", "return"]
                if in_loop:
                    kinds += ["break", "continue"]
                kind = rng.choice(kinds)
                arm = (kind, self.expr(scope, 1, functions)) \
                    if kind in ("value", "return") else (kind,)
                out.append(("match", name, self.cond(scope, functions),
                            self.expr(scope, 2, functions), arm))
                scope["ints"].append(name)
                scope["mutable"].append(name)
            elif r < 0.95 and in_loop:
                out.append(("if", self.cond(scope, functions),
                            [(rng.choice(["break", "continue"]),)], []))
            elif r < 0.97:
                out.append(("if", self.cond(scope, functions),
                            [("return", self.expr(scope, 1, functions))], []))
        return out

    def program(self):
        functions = []
        for index in range(self.rng.randint(2, 4)):
            scope = {"ints": ["a", "b"], "arrays": [], "mutable": []}
            body = self.block(scope, self.size, index, False)
            # What the function returns names the variables of its own
            # top level, which are all in scope at its end.
            top = {"ints": ["a", "b"] + [s[1] for s in body if s[0] in ("let", "match")],
                   "arrays": [(s[1], len(s[2])) for s in body if s[0] == "array"],
                   "mutable": []}
            functions.append((body, self.expr(top, 2, index)))
        args = (self.literal()[1], self.literal()[1])
        return functions, args


def lit(n, lang):
    if n == I32_MIN:
        return "(-2147483647 - 1)"
    return "(%d)" % n if n < 0 else str(n)


def show(e, lang):
    kind = e[0]
    if kind == "lit":
        return lit(e[1], lang)
    if kind == "var":
        return e[1]
    if kind == "bin" or kind == "cmp" or kind == "logic":
        return "(%s %s %s)" % (show(e[2], lang), e[1], show(e[3], lang))
    if kind == "neg":
        return "(-%s)" % show(e[1], lang)
    if kind == "call":
        return "f%d(%s, %s)" % (e[1], show(e[2], lang), show(e[3], lang))
    if kind == "index":
        if lang == "rust":
            # The inner cast keeps a literal an i32: without it rustc takes
            # the literal for a usize, which has no negative values.
            return "%s[((%s) as i32) as usize]" % (e[1], show(e[3], lang))
        return "%s[static_cast<std::size_t>(%s)]" % (e[1], show(e[3], lang))
    raise ValueError(kind)


def emit(block, lang, indent, out):
    pad = "  " * indent
    rust = lang == "rust"
    for s in block:
        kind = s[0]
        if kind == "let":
            out.append(pad + ("let mut %s: i32 = %s;" if rust else "int %s = %s;")
                       % (s[1], show(s[2], lang)))
        elif kind == "set":
            out.append(pad + "%s = %s;" % (s[1], show(s[2], lang)))
        elif kind == "array":
            items = ", ".join(show(e, lang) for e in s[2])
            if rust:
                out.append(pad + "let %s: [i32; %d] = [%s];" % (s[1], len(s[2]), items))
            else:
                out.append(pad + "[int; %d] %s{%s};" % (len(s[2]), s[1], items))
        elif kind == "if":
            out.append(pad + ("if %s {" if rust else "if (%s) {") % show(s[1], lang))
            emit(s[2], lang, indent + 1, out)
            if s[3]:
                out.append(pad + "} else {")
                emit(s[3], lang, indent + 1, out)
            out.append(pad + "}")
        elif kind == "while":
            counter, bound = s[1], s[2]
            # The counter is advanced first, so that 'continue' can't stop it.
            if rust:
                out.append(pad + "let mut %s: i32 = -1;" % counter)
                out.append(pad + "while %s < %d {" % (counter, bound - 1))
            else:
                out.append(pad + "int %s = -1;" % counter)
                out.append(pad + "while (%s < %d) {" % (counter, bound - 1))
            out.append(pad + "  %s += 1;" % counter)
            emit(s[3], lang, indent + 1, out)
            out.append(pad + "}")
        elif kind in ("break", "continue"):
            out.append(pad + kind + ";")
        elif kind == "return":
            out.append(pad + "return %s;" % show(s[1], lang))
        elif kind == "match":
            name, cond, payload, arm = s[1], s[2], s[3], s[4]
            jump = {"value": lambda: show(arm[1], lang),
                    "return": lambda: "return %s" % show(arm[1], lang),
                    "break": lambda: "break", "continue": lambda: "continue"}[arm[0]]()
            if rust:
                out.append(pad + "let %s_o: Opt = if %s { Opt::Some(%s) } else { Opt::None };"
                           % (name, show(cond, lang), show(payload, lang)))
                out.append(pad + "let mut %s: i32 = match %s_o { Opt::Some(x) => x, Opt::None => %s };"
                           % (name, name, jump))
            else:
                out.append(pad + "opt %s_o = .none;" % name)
                out.append(pad + "if (%s) %s_o = .some(%s);"
                           % (show(cond, lang), name, show(payload, lang)))
                out.append(pad + "int %s = match(%s_o) -> int { .some(x) => x; .none => %s; };"
                           % (name, name, jump))
        else:
            raise ValueError(kind)


def rust_source(functions, args):
    out = ["#![allow(unused, arithmetic_overflow, unconditional_panic, unreachable_code)]",
           "#[derive(Clone, Copy)]", "enum Opt { None, Some(i32) }", ""]
    for index, (body, result) in enumerate(functions):
        out.append("const fn f%d(a: i32, b: i32) -> i32 {" % index)
        emit(body, "rust", 1, out)
        out.append("  %s" % show(result, "rust"))
        out.append("}")
        out.append("")
    last = len(functions) - 1
    out.append("const R: i32 = f%d(%s, %s);" % (last, lit(args[0], "rust"), lit(args[1], "rust")))
    out.append('fn main() { println!("{}", R); }')
    return "\n".join(out) + "\n"


def cxx_source(functions, args):
    out = ["#feature on safety", "#include <cstddef>", "#include <cstdio>", "",
           "choice opt { none, some(int) };", ""]
    for index, (body, result) in enumerate(functions):
        out.append("constexpr int f%d(int a, int b) safe {" % index)
        emit(body, "cxx", 1, out)
        out.append("  return %s;" % show(result, "cxx"))
        out.append("}")
        out.append("")
    last = len(functions) - 1
    a, b = lit(args[0], "cxx"), lit(args[1], "cxx")
    out += ["constexpr int R = f%d(%s, %s);" % (last, a, b), "",
            "// The same call when the program runs, with arguments the compiler",
            "// can't see through.",
            "[[gnu::noinline]] static int run(int a, int b) { return f%d(a, b); }" % last,
            "int main() {", "  volatile int a = %s, b = %s;" % (a, b),
            '  std::printf("%d %d\\n", R, run(a, b));', "}"]
    return "\n".join(out) + "\n"


def one(seed, args):
    rng = random.Random(seed)
    functions, call = Gen(rng, args.size).program()
    base = os.path.join(args.out, "p%06d" % seed)
    rs, cpp = base + ".rs", base + ".cpp"
    with open(rs, "w") as f:
        f.write(rust_source(functions, call))
    with open(cpp, "w") as f:
        f.write(cxx_source(functions, call))

    def run(command):
        try:
            return subprocess.run(command, capture_output=True, text=True, timeout=120)
        except subprocess.TimeoutExpired:
            return None

    rust = run([args.rustc, "--edition", "2021", "-o", base + ".rust", rs])
    if rust is None:
        rust_result, rust_text = "broken", "rustc took too long"
    elif rust.returncode == 0:
        ran = run([base + ".rust"])
        rust_result, rust_text = ran.stdout.strip(), rust.stderr
    elif "E0080" in rust.stderr:
        rust_result, rust_text = "error", rust.stderr
    else:
        rust_result, rust_text = "broken", rust.stderr

    # A function that can never be evaluated is not an error of its own
    # here, as it is none in Rust: only the constant that calls it is.
    cxx = run([args.clang, "-std=c++20", "-w", "-Wno-invalid-constexpr", "-x", "c++",
               cpp, "-o", base + ".cxx", "-lstdc++"])
    if cxx is None:
        cxx_result, cxx_text = "broken", "the compiler took too long"
    elif cxx.returncode == 0:
        ran = run([base + ".cxx"])
        values = ran.stdout.split() if ran else []
        cxx_text = cxx.stderr
        if len(values) != 2:
            cxx_result = "broken"
            cxx_text += "\nthe program printed: %r" % (ran.stdout if ran else None)
        elif values[0] != values[1]:
            cxx_result = "constant %s, when run %s" % (values[0], values[1])
        else:
            cxx_result = values[0]
    else:
        errors = [row for row in cxx.stderr.splitlines() if " error: " in row]
        constant = all("must be initialized by a constant expression" in row
                       for row in errors) and errors
        cxx_result, cxx_text = ("error" if constant else "broken"), cxx.stderr

    agree = rust_result == cxx_result and rust_result != "broken"
    if agree and not args.keep:
        for ext in (".rs", ".cpp", ".rust", ".cxx"):
            if os.path.exists(base + ext):
                os.remove(base + ext)
    elif not agree:
        with open(base + ".txt", "w") as f:
            f.write("rustc: %s\nSafe C++: %s\n\n--- rustc\n%s\n--- Safe C++\n%s\n"
                    % (rust_result, cxx_result, rust_text, cxx_text))
    return seed, rust_result, cxx_result


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--clang", required=True, help="the Safe C++ compiler")
    parser.add_argument("--rustc", default="rustc")
    parser.add_argument("--out", default="const-diff-out")
    parser.add_argument("--count", type=int, default=200)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--size", type=int, default=5,
                        help="how many statements a block may hold")
    parser.add_argument("--keep", action="store_true",
                        help="keep the programs that agree too")
    args = parser.parse_args()
    if not shutil.which(args.rustc):
        sys.exit("rustc not found: %s" % args.rustc)
    os.makedirs(args.out, exist_ok=True)

    values = errors = 0
    disagreed, broken = [], []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for seed, rust, cxx in pool.map(lambda s: one(s, args),
                                        range(args.seed, args.seed + args.count)):
            if "broken" in (rust, cxx):
                broken.append((seed, rust, cxx))
            elif rust != cxx:
                disagreed.append((seed, rust, cxx))
            elif rust == "error":
                errors += 1
            else:
                values += 1
    print("%d programs: %d agree on a value, %d agree on an error, "
          "%d disagree, %d refused for another reason"
          % (args.count, values, errors, len(disagreed), len(broken)))
    for seed, rust, cxx in disagreed[:20]:
        print("  p%06d  rustc: %s   Safe C++: %s" % (seed, rust, cxx))
    for seed, rust, cxx in broken[:10]:
        print("  p%06d  refused: rustc %s, Safe C++ %s" % (seed, rust, cxx))
    if disagreed or broken:
        print("kept in %s" % os.path.abspath(args.out))
    return 1 if disagreed or broken else 0


if __name__ == "__main__":
    sys.exit(main())
