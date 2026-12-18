#!/usr/bin/env python3
"""Differential test of the Safe C++ borrow checker against rustc.

Generates small random programs of owned values (ints, a struct, strings,
vectors), borrows and reborrows of them, a struct with a lifetime parameter,
vectors of borrows, writes, reads, moves, calls, iteration, blocks, branches
and loops; writes each one in Rust and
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
struct V<'a> { p: &'a i32 }
fn cond() -> bool { true }
fn pick<'a>(x: &'a i32, y: &'a i32) -> &'a i32 { if cond() { x } else { y } }
fn first<'a, 'b>(x: &'a i32, y: &'b i32) -> &'a i32 { x }
fn longer<'a: 'b, 'b>(x: &'a i32, y: &'b i32) -> &'b i32 { x }
fn idm<'a>(x: &'a mut i32) -> &'a mut i32 { x }
fn bump(x: &mut i32) { *x += 1; }
pub fn test() -> i32 {
    let mut sink = 0i32;
"""
RUST_END = "    sink\n}\n"

CXX_PRELUDE = """\
#feature on safety
#include <std2/core.h>
struct S { int a; int b; };
struct V/(a) { const int^/a p; };
bool cond() safe { return true; }
auto pick/(a)(const int^/a x, const int^/a y) safe -> const int^/a { if (cond()) return x; return y; }
auto first/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a { return x; }
auto longer/(a, b where a : b)(const int^/a x, const int^/b y) safe -> const int^/b { return x; }
auto idm/(a)(int^/a x) safe -> int^/a { return x; }
void bump(int^ x) safe { *x += 1; }
int test() safe {
  int sink = 0;
"""
CXX_END = "  return sink;\n}\n"


class Var:
    def __init__(self, name, kind):
        self.name = name
        # 'int', 'S': owned values. 'shr', 'mut': borrows of an int.
        # 'str': an owned string; 'sref', 'smut': borrows of one.
        # 'vec': a vector of ints; 'vref': a vector of shared borrows.
        # 'view': a struct that holds a shared borrow.
        self.kind = kind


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
        self.actions = [
            (14, self.decl_int), (4, self.decl_struct), (10, self.decl_shared),
            (10, self.decl_mutable), (3, self.decl_late), (6, self.assign_shared),
            (3, self.copy_shared), (8, self.write), (10, self.read),
            (3, self.move_struct), (5, self.call_shared), (2, self.call_bump),
            (3, self.call_idm), (4, self.decl_string), (3, self.move_string),
            (2, self.assign_string), (3, self.push_string), (3, self.len_string),
            (4, self.borrow_string), (3, self.use_string_borrow),
            (4, self.decl_vector), (4, self.push_vector), (2, self.clear_vector),
            (4, self.element_borrow), (3, self.for_vector),
            (3, self.decl_borrow_vector), (4, self.push_borrow_vector),
            (3, self.read_borrow_vector), (4, self.decl_view),
            (3, self.use_view), (2, self.assign_view), (9, self.nested),
        ]
        self.total = sum(w for w, _ in self.actions)

    # Names and scopes.
    def fresh(self, prefix):
        self.counter += 1
        return "%s%d" % (prefix, self.counter)

    def visible(self, kind=None):
        return [v for scope in self.scopes for v in scope
                if kind is None or v.kind == kind]

    def one(self, kind):
        vs = self.visible(kind)
        return self.rng.choice(vs) if vs else None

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
    def place(self, for_write=False):
        choices = []
        for v in self.visible('int'):
            choices.append((v.name, v.name))
        for v in self.visible('S'):
            if for_write and v.name in self.moved:
                continue
            for f in ('a', 'b'):
                choices.append(("%s.%s" % (v.name, f), "%s.%s" % (v.name, f)))
        for v in self.visible('mut'):
            choices.append(("*" + v.name, "*" + v.name))
        return self.rng.choice(choices) if choices else None

    # A shared borrow value: an existing shared borrow, the borrow a view
    # holds, or a new one.
    def shared_value(self):
        r = self.rng.random()
        if r < 0.4 and self.visible('shr'):
            v = self.one('shr')
            return (v.name, v.name)
        if r < 0.5 and self.visible('view'):
            v = self.one('view')
            return (v.name + ".p", v.name + ".p")
        p = self.place()
        if not p:
            return None
        return ("&" + p[0], "^const " + p[1])

    # Statements. Each returns False when it has nothing to work on.
    def decl_int(self):
        name = self.fresh("x")
        val = self.rng.randrange(10)
        self.emit("let mut %s = %d;" % (name, val), "int %s = %d;" % (name, val))
        self.declare(name, 'int')

    def decl_struct(self):
        name = self.fresh("s")
        self.emit("let mut %s = S { a: 1, b: 2 };" % name, "S %s{1, 2};" % name)
        self.declare(name, 'S')

    def decl_shared(self):
        p = self.place()
        if not p:
            return False
        name = self.fresh("r")
        self.emit("let mut %s = &%s;" % (name, p[0]),
                  "const int^ %s = ^const %s;" % (name, p[1]))
        self.declare(name, 'shr')

    def decl_mutable(self):
        p = self.place()
        if not p:
            return False
        name = self.fresh("m")
        self.emit("let mut %s = &mut %s;" % (name, p[0]),
                  "int^ %s = ^%s;" % (name, p[1]))
        self.declare(name, 'mut')

    def decl_late(self):
        name = self.fresh("k")
        self.emit("let mut %s: &i32;" % name, "const int^ %s;" % name)
        self.declare(name, 'shr')

    def assign_shared(self):
        v, p = self.one('shr'), self.place()
        if not v or not p:
            return False
        self.emit("%s = &%s;" % (v.name, p[0]),
                  "%s = ^const %s;" % (v.name, p[1]))

    def copy_shared(self):
        v, src = self.one('shr'), self.shared_value()
        if not v or not src:
            return False
        self.emit("%s = %s;" % (v.name, src[0]), "%s = %s;" % (v.name, src[1]))

    def write(self):
        p = self.place(for_write=True)
        if not p:
            return False
        val = self.rng.randrange(10)
        self.emit("%s = %d;" % (p[0], val), "%s = %d;" % (p[1], val))

    def read(self):
        v = self.one('shr')
        if v and self.rng.random() < 0.6:
            self.emit("sink += *%s;" % v.name, "sink += *%s;" % v.name)
            return
        p = self.place()
        if not p:
            return False
        self.emit("sink += %s;" % p[0], "sink += %s;" % p[1])

    def move_struct(self):
        old = self.one('S')
        if not old:
            return False
        name = self.fresh("s")
        self.emit("let mut %s = %s;" % (name, old.name),
                  "S %s = rel %s;" % (name, old.name))
        self.declare(name, 'S')
        self.moved.add(old.name)

    def call_shared(self):
        a, b = self.shared_value(), self.shared_value()
        if not a or not b:
            return False
        fn = self.rng.choice(["pick", "first", "longer"])
        name = self.fresh("r")
        self.emit("let mut %s = %s(%s, %s);" % (name, fn, a[0], b[0]),
                  "const int^ %s = %s(%s, %s);" % (name, fn, a[1], b[1]))
        self.declare(name, 'shr')

    def call_bump(self):
        p = self.place()
        if not p:
            return False
        self.emit("bump(&mut %s);" % p[0], "bump(^%s);" % p[1])

    def call_idm(self):
        p = self.place()
        if not p:
            return False
        name = self.fresh("m")
        self.emit("let mut %s = idm(&mut %s);" % (name, p[0]),
                  "int^ %s = idm(^%s);" % (name, p[1]))
        self.declare(name, 'mut')

    # Strings: an owned type with a destructor.
    def decl_string(self):
        name = self.fresh("t")
        self.emit('let mut %s = String::from("a");' % name,
                  'std2::string %s("a");' % name)
        self.declare(name, 'str')

    def move_string(self):
        old = self.one('str')
        if not old:
            return False
        name = self.fresh("t")
        self.emit("let mut %s = %s;" % (name, old.name),
                  "std2::string %s = rel %s;" % (name, old.name))
        self.declare(name, 'str')

    def assign_string(self):
        v = self.one('str')
        if not v:
            return False
        self.emit('%s = String::from("b");' % v.name,
                  '%s = std2::string("b");' % v.name)

    def push_string(self):
        v = self.one('str')
        if not v:
            return False
        self.emit("%s.push('x');" % v.name, "mut %s.push_back('x');" % v.name)

    def len_string(self):
        v = self.one('str')
        if not v:
            return False
        self.emit("sink += %s.len() as i32;" % v.name,
                  "sink += static_cast<int>(%s.size());" % v.name)

    def borrow_string(self):
        v = self.one('str')
        if not v:
            return False
        if self.rng.random() < 0.5:
            name = self.fresh("q")
            self.emit("let mut %s = &%s;" % (name, v.name),
                      "const std2::string^ %s = ^const %s;" % (name, v.name))
            self.declare(name, 'sref')
        else:
            name = self.fresh("w")
            self.emit("let mut %s = &mut %s;" % (name, v.name),
                      "std2::string^ %s = ^%s;" % (name, v.name))
            self.declare(name, 'smut')

    def use_string_borrow(self):
        r = self.rng.random()
        if r < 0.4 and self.visible('sref'):
            v = self.one('sref')
            self.emit("sink += %s.len() as i32;" % v.name,
                      "sink += static_cast<int>(%s.size());" % v.name)
        elif r < 0.8 and self.visible('smut'):
            v = self.one('smut')
            self.emit("%s.push('y');" % v.name,
                      "mut %s.push_back('y');" % v.name)
        elif self.visible('sref') and self.visible('str'):
            v, t = self.one('sref'), self.one('str')
            self.emit("%s = &%s;" % (v.name, t.name),
                      "%s = ^const %s;" % (v.name, t.name))
        else:
            return False

    # Vectors of ints: borrows of elements, iteration, two-phase calls.
    def decl_vector(self):
        name = self.fresh("v")
        self.emit("let mut %s: Vec<i32> = Vec::new();" % name,
                  "std2::vector<int> %s{};" % name)
        self.declare(name, 'vec')

    def push_vector(self):
        v = self.one('vec')
        if not v:
            return False
        if self.rng.random() < 0.3:
            self.emit("%s.push(%s.len() as i32);" % (v.name, v.name),
                      "mut %s.push_back(static_cast<int>(%s.size()));" %
                      (v.name, v.name))
            return
        p = self.place()
        arg = p if p and self.rng.random() < 0.5 else ("1", "1")
        self.emit("%s.push(%s);" % (v.name, arg[0]),
                  "mut %s.push_back(%s);" % (v.name, arg[1]))

    def clear_vector(self):
        v = self.one('vec')
        if not v:
            return False
        self.emit("%s.clear();" % v.name, "mut %s.clear();" % v.name)

    def element_borrow(self):
        v = self.one('vec')
        if not v:
            return False
        name = self.fresh("r")
        self.emit("let mut %s = &%s[0];" % (name, v.name),
                  "const int^ %s = ^const %s[0];" % (name, v.name))
        self.declare(name, 'shr')

    def for_vector(self):
        v = self.one('vec')
        if not v or self.depth >= 3:
            return False
        name = self.fresh("e")
        self.open("for mut %s in %s.iter() {" % (name, v.name),
                  "for (const int^ %s : %s.iter()) {" % (name, v.name))
        self.declare(name, 'shr')
        self.body(self.rng.randrange(1, 4))
        self.close()

    # Vectors that hold borrows.
    def decl_borrow_vector(self):
        name = self.fresh("b")
        self.emit("let mut %s: Vec<&i32> = Vec::new();" % name,
                  "std2::vector<const int^> %s{};" % name)
        self.declare(name, 'vref')

    def push_borrow_vector(self):
        v, src = self.one('vref'), self.shared_value()
        if not v or not src:
            return False
        self.emit("%s.push(%s);" % (v.name, src[0]),
                  "mut %s.push_back(%s);" % (v.name, src[1]))

    def read_borrow_vector(self):
        v = self.one('vref')
        if not v:
            return False
        if self.rng.random() < 0.5:
            self.emit("sink += *%s[0];" % v.name, "sink += *%s[0];" % v.name)
        else:
            self.emit("sink += %s.len() as i32;" % v.name,
                      "sink += static_cast<int>(%s.size());" % v.name)

    # A struct with a lifetime parameter.
    def decl_view(self):
        src = self.shared_value()
        if not src:
            return False
        name = self.fresh("c")
        self.emit("let mut %s = V { p: %s };" % (name, src[0]),
                  "V %s{%s};" % (name, src[1]))
        self.declare(name, 'view')

    def use_view(self):
        v = self.one('view')
        if not v:
            return False
        if self.rng.random() < 0.5:
            self.emit("sink += *%s.p;" % v.name, "sink += *%s.p;" % v.name)
        else:
            name = self.fresh("r")
            self.emit("let mut %s = %s.p;" % (name, v.name),
                      "const int^ %s = %s.p;" % (name, v.name))
            self.declare(name, 'shr')

    def assign_view(self):
        v, src = self.one('view'), self.shared_value()
        if not v or not src:
            return False
        self.emit("%s.p = %s;" % (v.name, src[0]), "%s.p = %s;" % (v.name, src[1]))

    def nested(self):
        if self.depth >= 3:
            return False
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

    def statement(self):
        for _ in range(20):
            r = self.rng.randrange(self.total)
            for weight, action in self.actions:
                if r < weight:
                    break
                r -= weight
            if action() is not False:
                return
        self.decl_int()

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
    ap.add_argument("--size", type=int, default=12)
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
