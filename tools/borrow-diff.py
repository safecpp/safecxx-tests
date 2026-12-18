#!/usr/bin/env python3
"""Differential test of the Safe C++ borrow checker against rustc.

Generates small random programs of owned values, borrows, reborrows, writes,
reads, moves, calls, blocks, branches and loops; writes each one in Rust and
in Safe C++; and asks both compilers whether it is accepted. Nothing that is
generated is ever run: rustc stops after its analysis (--emit=metadata) and
clang is given -fsyntax-only.

A program Rust rejects and Safe C++ accepts is a candidate soundness hole. A
program Rust accepts and Safe C++ rejects is a candidate false positive. Both
kinds are saved, as a .rs and a .cpp file with the two compilers' messages,
under the output directory.

Only constructs with the same meaning in both languages are generated. In
particular a mutable borrow is never copied (Rust moves it, Safe C++
reborrows), only reborrowed explicitly.

Usage:
  borrow-diff.py --clang PATH [--rustc PATH] [--out DIR] [--count N]
                 [--seed N] [--jobs N] [--size N]
"""

import argparse
import concurrent.futures
import os
import random
import subprocess
import sys

RUST_PRELUDE = """\
#![allow(warnings)]
struct S { a: i32, b: i32 }
fn cond() -> bool { true }
fn pick<'a>(x: &'a i32, y: &'a i32) -> &'a i32 { if cond() { x } else { y } }
fn first<'a, 'b>(x: &'a i32, y: &'b i32) -> &'a i32 { x }
fn bump(x: &mut i32) { *x += 1; }
pub fn test() -> i32 {
    let mut sink = 0i32;
"""
RUST_END = "    sink\n}\n"

CXX_PRELUDE = """\
#feature on safety
struct S { int a; int b; };
bool cond() safe { return true; }
auto pick/(a)(const int^/a x, const int^/a y) safe -> const int^/a { if (cond()) return x; return y; }
auto first/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a { return x; }
void bump(int^ x) safe { *x += 1; }
int test() safe {
  int sink = 0;
"""
CXX_END = "  return sink;\n}\n"


class Var:
    def __init__(self, name, kind):
        self.name = name
        self.kind = kind  # 'int', 'S', 'shr', 'mut'


class Generator:
    def __init__(self, rng, size):
        self.rng = rng
        self.size = size
        self.scopes = [[]]
        self.counter = 0
        self.rust = []
        self.cxx = []
        self.depth = 0
        self.moved = set()

    # Names and scopes.
    def fresh(self, prefix):
        self.counter += 1
        return "%s%d" % (prefix, self.counter)

    def visible(self, kind=None):
        return [v for scope in self.scopes for v in scope
                if kind is None or v.kind == kind]

    def declare(self, name, kind):
        self.scopes[-1].append(Var(name, kind))

    def emit(self, rust, cxx):
        self.rust.append("    " * (self.depth + 1) + rust)
        self.cxx.append("  " * (self.depth + 1) + cxx)

    # An int place: (rust text, c++ text), or None if there is none. With
    # for_write, the members of a struct that was moved anywhere earlier are
    # left out: assigning to an int member of a moved object is an error in
    # Rust and allowed in Safe C++ (members without a destructor may be
    # assigned one at a time), a difference that is by design.
    def place(self, allow_through_mut=True, for_write=False):
        choices = []
        for v in self.visible('int'):
            choices.append((v.name, v.name))
        for v in self.visible('S'):
            if for_write and v.name in self.moved:
                continue
            for f in ('a', 'b'):
                choices.append(("%s.%s" % (v.name, f), "%s.%s" % (v.name, f)))
        if allow_through_mut:
            for v in self.visible('mut'):
                choices.append(("*" + v.name, "*" + v.name))
        return self.rng.choice(choices) if choices else None

    # A shared borrow value: an existing shared borrow or a new one.
    def shared_value(self):
        shr = self.visible('shr')
        if shr and self.rng.random() < 0.5:
            v = self.rng.choice(shr)
            return (v.name, v.name)
        p = self.place()
        if not p:
            return None
        return ("&" + p[0], "^const " + p[1])

    def statement(self):
        r = self.rng.random()
        ints = self.visible('int')
        if r < 0.14 or not ints:
            name = self.fresh("x")
            val = self.rng.randrange(10)
            self.emit("let mut %s = %d;" % (name, val),
                      "int %s = %d;" % (name, val))
            self.declare(name, 'int')
        elif r < 0.19:
            name = self.fresh("s")
            self.emit("let mut %s = S { a: 1, b: 2 };" % name,
                      "S %s{1, 2};" % name)
            self.declare(name, 'S')
        elif r < 0.31:
            p = self.place()
            name = self.fresh("r")
            self.emit("let mut %s = &%s;" % (name, p[0]),
                      "const int^ %s = ^const %s;" % (name, p[1]))
            self.declare(name, 'shr')
        elif r < 0.43:
            p = self.place()
            name = self.fresh("m")
            self.emit("let mut %s = &mut %s;" % (name, p[0]),
                      "int^ %s = ^%s;" % (name, p[1]))
            self.declare(name, 'mut')
        elif r < 0.47:
            name = self.fresh("k")
            self.emit("let mut %s: &i32;" % name, "const int^ %s;" % name)
            self.declare(name, 'shr')
        elif r < 0.55 and self.visible('shr'):
            v = self.rng.choice(self.visible('shr'))
            p = self.place()
            self.emit("%s = &%s;" % (v.name, p[0]),
                      "%s = ^const %s;" % (v.name, p[1]))
        elif r < 0.65:
            p = self.place(for_write=True)
            val = self.rng.randrange(10)
            self.emit("%s = %d;" % (p[0], val), "%s = %d;" % (p[1], val))
        elif r < 0.77:
            shr = self.visible('shr')
            if shr and self.rng.random() < 0.6:
                v = self.rng.choice(shr)
                self.emit("sink += *%s;" % v.name, "sink += *%s;" % v.name)
            else:
                p = self.place()
                self.emit("sink += %s;" % p[0], "sink += %s;" % p[1])
        elif r < 0.81 and self.visible('S'):
            old = self.rng.choice(self.visible('S'))
            name = self.fresh("s")
            self.emit("let mut %s = %s;" % (name, old.name),
                      "S %s = rel %s;" % (name, old.name))
            self.declare(name, 'S')
            self.moved.add(old.name)
        elif r < 0.87:
            a, b = self.shared_value(), self.shared_value()
            if a and b:
                fn = self.rng.choice(["pick", "first"])
                name = self.fresh("r")
                self.emit("let mut %s = %s(%s, %s);" % (name, fn, a[0], b[0]),
                          "const int^ %s = %s(%s, %s);" % (name, fn, a[1], b[1]))
                self.declare(name, 'shr')
        elif r < 0.90:
            p = self.place()
            self.emit("bump(&mut %s);" % p[0], "bump(^%s);" % p[1])
        elif self.depth < 3:
            kind = self.rng.choice(["block", "block", "if", "while"])
            n = self.rng.randrange(1, 4)
            if kind == "block":
                self.open("{", "{")
                self.body(n)
                self.close()
            elif kind == "if":
                self.open("if cond() {", "if (cond()) {")
                self.body(n)
                self.close()
                if self.rng.random() < 0.5:
                    self.open("else {", "else {")
                    self.body(self.rng.randrange(1, 3))
                    self.close()
            else:
                self.open("while cond() {", "while (cond()) {")
                self.body(n)
                self.close()

    def open(self, rust, cxx):
        self.emit(rust, cxx)
        self.depth += 1
        self.scopes.append([])

    def close(self):
        self.scopes.pop()
        self.depth -= 1
        self.emit("}", "}")

    def body(self, n):
        for _ in range(n):
            self.statement()

    def program(self):
        self.body(self.size)
        return (RUST_PRELUDE + "\n".join(self.rust) + "\n" + RUST_END,
                CXX_PRELUDE + "\n".join(self.cxx) + "\n" + CXX_END)


def run(cmd):
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       text=True, timeout=120)
    return p.returncode, p.stdout


def check(args, seed):
    rng = random.Random(seed)
    rust, cxx = Generator(rng, args.size).program()
    work = os.path.join(args.out, "work")
    rs = os.path.join(work, "p%d.rs" % seed)
    cpp = os.path.join(work, "p%d.cpp" % seed)
    with open(rs, "w") as f:
        f.write(rust)
    with open(cpp, "w") as f:
        f.write(cxx)
    rc_rust, out_rust = run([args.rustc, "--edition", "2021", "--crate-type",
                             "lib", "--emit=metadata", "--out-dir", work,
                             "--crate-name", "p%d" % seed, rs])
    rc_cxx, out_cxx = run([args.clang, "-std=c++20", "-fsyntax-only", cpp])
    meta = os.path.join(work, "libp%d.rmeta" % seed)
    if os.path.exists(meta):
        os.remove(meta)
    rust_ok, cxx_ok = rc_rust == 0, rc_cxx == 0
    if rust_ok == cxx_ok:
        os.remove(rs)
        os.remove(cpp)
        return ("accept" if rust_ok else "reject"), seed
    kind = "unsound" if cxx_ok else "strict"
    dest = os.path.join(args.out, kind)
    os.replace(rs, os.path.join(dest, "p%d.rs" % seed))
    os.replace(cpp, os.path.join(dest, "p%d.cpp" % seed))
    with open(os.path.join(dest, "p%d.txt" % seed), "w") as f:
        f.write("== rustc (exit %d)\n%s\n== clang (exit %d)\n%s" %
                (rc_rust, out_rust, rc_cxx, out_cxx))
    return kind, seed


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--clang", required=True)
    ap.add_argument("--rustc", default="rustc")
    ap.add_argument("--out", default="build/borrow-diff")
    ap.add_argument("--count", type=int, default=200)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--size", type=int, default=9)
    args = ap.parse_args()
    for d in ("work", "unsound", "strict"):
        os.makedirs(os.path.join(args.out, d), exist_ok=True)
    totals = {"accept": 0, "reject": 0, "unsound": [], "strict": []}
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for kind, seed in pool.map(lambda s: check(args, s),
                                   range(args.seed, args.seed + args.count)):
            if kind in ("accept", "reject"):
                totals[kind] += 1
            else:
                totals[kind].append(seed)
    print("programs: %d" % args.count)
    print("both accept: %d" % totals["accept"])
    print("both reject: %d" % totals["reject"])
    print("Rust rejects, Safe C++ accepts (candidate hole): %d %s" %
          (len(totals["unsound"]), totals["unsound"][:40]))
    print("Rust accepts, Safe C++ rejects (candidate false positive): %d %s" %
          (len(totals["strict"]), totals["strict"][:40]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
