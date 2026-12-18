#!/usr/bin/env python3
"""Differential test of the Safe C++ borrow checker against rustc.

Generates small random programs of owned values (ints, structs, strings,
vectors, boxes, optionals, maps), borrows and reborrows of them, slices,
structs that hold a shared or mutable borrow (with and without a destructor,
generic or not), choices, cells, reference-counted values, vectors and
optionals of borrows, writes, reads, whole and partial moves, explicit
drops, generic and lifetime-constrained calls, match, iteration, blocks,
branches, loops and early exits; writes each one in Rust and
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
use std::collections::BTreeMap;
use std::cell::Cell;
use std::rc::Rc;
struct S { a: i32, b: i32 }
struct V<'a> { p: &'a i32 }
struct P { n: String, m: String }
enum E { A(i32), B(String), C }
struct W<T> { v: T }
struct M<'a> { p: &'a mut i32 }
struct D<'a> { p: &'a i32 }
impl<'a> Drop for D<'a> { fn drop(&mut self) {} }
fn ident<T>(x: T) -> T { x }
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
struct P { std2::string n; std2::string m; };
choice E { default c, a(int), b(std2::string) };
template<class T> struct W { T v; };
struct M/(a) { int^/a p; };
struct D/(a) { const int^/a p; ~D() safe {} };
template<class T> T ident(T x) safe { return rel x; }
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
        # 'view': a struct that holds a shared borrow; 'dtor': the same with
        # a destructor. 'box': a box of an int. 'opt': an optional string.
        # 'slice': a shared slice of ints. 'map': a map from int to int.
        # 'pair': a struct of two strings, for partial moves.
        # 'enum': a choice of an int, a string or nothing. 'wrap': a generic
        # struct that holds a shared borrow. 'mview': a struct that holds a
        # mutable borrow. 'cell', 'cref': a cell of an int and a borrow of
        # one. 'rc': a reference-counted int. 'oref': an optional borrow.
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
        self.loops = 0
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
            (4, self.decl_box), (2, self.move_box), (3, self.decl_optional),
            (3, self.match_optional), (2, self.move_optional),
            (3, self.decl_dtor), (2, self.use_dtor), (3, self.call_ident),
            (3, self.element_mutable), (3, self.decl_slice),
            (3, self.use_slice), (3, self.decl_map), (3, self.insert_map),
            (3, self.get_map), (3, self.decl_pair), (4, self.member_move),
            (3, self.member_assign), (3, self.member_use),
            (2, self.move_pair),
            (4, self.decl_choice), (3, self.match_choice),
            (3, self.match_choice_borrow), (2, self.change_choice),
            (3, self.decl_wrap), (2, self.use_wrap), (3, self.decl_cell),
            (3, self.use_cell), (2, self.borrow_cell), (3, self.decl_rc),
            (3, self.use_rc), (4, self.explicit_drop),
            (3, self.reassign_mutable), (3, self.decl_mview),
            (3, self.decl_optional_borrow), (3, self.use_optional_borrow),
            (4, self.early_exit),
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
        for v in self.visible('mut') + self.visible('box'):
            choices.append(("*" + v.name, "*" + v.name))
        for v in self.visible('mview'):
            choices.append(("*%s.p" % v.name, "*%s.p" % v.name))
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
        if r < 0.58 and self.visible('wrap'):
            v = self.one('wrap')
            return (v.name + ".v", v.name + ".v")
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
                  "int^ %s = ^mut %s;" % (name, p[1]))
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
        self.emit("%s = %d;" % (p[0], val), "mut %s = %d;" % (p[1], val))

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
        self.emit("bump(&mut %s);" % p[0], "bump(^mut %s);" % p[1])

    def call_idm(self):
        p = self.place()
        if not p:
            return False
        name = self.fresh("m")
        self.emit("let mut %s = idm(&mut %s);" % (name, p[0]),
                  "int^ %s = idm(^mut %s);" % (name, p[1]))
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
        self.loops += 1
        self.body(self.rng.randrange(1, 4))
        self.loops -= 1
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

    # A box of an int: an owning pointer, read and written through '*'.
    def decl_box(self):
        name = self.fresh("o")
        self.emit("let mut %s = Box::new(5);" % name,
                  "std2::box<int> %s(5);" % name)
        self.declare(name, 'box')

    def move_box(self):
        old = self.one('box')
        if not old:
            return False
        name = self.fresh("o")
        self.emit("let mut %s = %s;" % (name, old.name),
                  "std2::box<int> %s = rel %s;" % (name, old.name))
        self.declare(name, 'box')

    # An optional string, read through a match that borrows the payload.
    def decl_optional(self):
        name = self.fresh("n")
        self.emit('let mut %s: Option<String> = Some(String::from("a"));' % name,
                  'std2::optional<std2::string> %s = .some(std2::string("a"));'
                  % name)
        self.declare(name, 'opt')

    def match_optional(self):
        v = self.one('opt')
        if not v:
            return False
        self.emit("sink += match &%s { Some(t) => t.len() as i32, None => 0 };"
                  % v.name,
                  "sink += match (%s) -> int { .some(^const t) => "
                  "static_cast<int>(t.size()); .none => 0; };" % v.name)

    def move_optional(self):
        v = self.one('opt')
        if not v:
            return False
        if self.rng.random() < 0.5:
            name = self.fresh("n")
            self.emit("let mut %s = %s;" % (name, v.name),
                      "std2::optional<std2::string> %s = rel %s;" %
                      (name, v.name))
            self.declare(name, 'opt')
        else:
            self.emit("%s = None;" % v.name, "%s = .none;" % v.name)

    # A struct that holds a borrow and has a destructor: destroying it is a
    # use of the borrow.
    def decl_dtor(self):
        src = self.shared_value()
        if not src:
            return False
        name = self.fresh("d")
        self.emit("let mut %s = D { p: %s };" % (name, src[0]),
                  "D %s{%s};" % (name, src[1]))
        self.declare(name, 'dtor')

    def use_dtor(self):
        v = self.one('dtor')
        if not v:
            return False
        self.emit("sink += *%s.p;" % v.name, "sink += *%s.p;" % v.name)

    # A generic function that returns its argument.
    def call_ident(self):
        if self.rng.random() < 0.5:
            src = self.shared_value()
            if not src:
                return False
            name = self.fresh("r")
            self.emit("let mut %s = ident(%s);" % (name, src[0]),
                      "const int^ %s = ident(%s);" % (name, src[1]))
            self.declare(name, 'shr')
        else:
            old = self.one('str')
            if not old:
                return False
            name = self.fresh("t")
            self.emit("let mut %s = ident(%s);" % (name, old.name),
                      "std2::string %s = ident(rel %s);" % (name, old.name))
            self.declare(name, 'str')

    def element_mutable(self):
        v = self.one('vec')
        if not v:
            return False
        name = self.fresh("m")
        self.emit("let mut %s = &mut %s[0];" % (name, v.name),
                  "int^ %s = ^mut %s[0];" % (name, v.name))
        self.declare(name, 'mut')

    # Slices of a vector.
    def decl_slice(self):
        v = self.one('vec')
        if not v:
            return False
        name = self.fresh("l")
        self.emit("let mut %s = &%s[..];" % (name, v.name),
                  "const [int; dyn]^ %s = %s.slice();" % (name, v.name))
        self.declare(name, 'slice')

    def use_slice(self):
        v = self.one('slice')
        if not v:
            return False
        if self.rng.random() < 0.5:
            self.emit("sink += %s[0];" % v.name, "sink += %s[0];" % v.name)
        else:
            name = self.fresh("r")
            self.emit("let mut %s = &%s[0];" % (name, v.name),
                      "const int^ %s = ^const %s[0];" % (name, v.name))
            self.declare(name, 'shr')

    # Maps: a lookup borrows the map, not the key it was given.
    def decl_map(self):
        name = self.fresh("g")
        self.emit("let mut %s: BTreeMap<i32, i32> = BTreeMap::new();" % name,
                  "std2::map<int, int> %s{};" % name)
        self.declare(name, 'map')

    def insert_map(self):
        v = self.one('map')
        if not v:
            return False
        self.emit("%s.insert(1, 2);" % v.name, "mut %s.insert(1, 2);" % v.name)

    def get_map(self):
        v, key = self.one('map'), self.place()
        if not v or not key:
            return False
        name = self.fresh("r")
        self.emit("let mut %s = %s.get(&%s).unwrap();" % (name, v.name, key[0]),
                  "const int^ %s = %s.get(^const %s).unwrap();" %
                  (name, v.name, key[1]))
        self.declare(name, 'shr')

    # A struct of two strings: members are moved out and put back.
    def decl_pair(self):
        name = self.fresh("p")
        self.emit('let mut %s = P { n: String::from("a"), m: String::from("b") };'
                  % name,
                  'P %s{std2::string("a"), std2::string("b")};' % name)
        self.declare(name, 'pair')

    def member_move(self):
        v = self.one('pair')
        if not v:
            return False
        f = self.rng.choice(["n", "m"])
        name = self.fresh("t")
        self.emit("let mut %s = %s.%s;" % (name, v.name, f),
                  "std2::string %s = rel %s.%s;" % (name, v.name, f))
        self.declare(name, 'str')

    def member_assign(self):
        v = self.one('pair')
        if not v:
            return False
        f = self.rng.choice(["n", "m"])
        self.emit('%s.%s = String::from("c");' % (v.name, f),
                  '%s.%s = std2::string("c");' % (v.name, f))

    def member_use(self):
        v = self.one('pair')
        if not v:
            return False
        f = self.rng.choice(["n", "m"])
        r = self.rng.random()
        if r < 0.4:
            self.emit("sink += %s.%s.len() as i32;" % (v.name, f),
                      "sink += static_cast<int>(%s.%s.size());" % (v.name, f))
        elif r < 0.7:
            name = self.fresh("q")
            self.emit("let mut %s = &%s.%s;" % (name, v.name, f),
                      "const std2::string^ %s = ^const %s.%s;" %
                      (name, v.name, f))
            self.declare(name, 'sref')
        else:
            name = self.fresh("w")
            self.emit("let mut %s = &mut %s.%s;" % (name, v.name, f),
                      "std2::string^ %s = ^mut %s.%s;" % (name, v.name, f))
            self.declare(name, 'smut')

    def move_pair(self):
        old = self.one('pair')
        if not old:
            return False
        name = self.fresh("p")
        self.emit("let mut %s = %s;" % (name, old.name),
                  "P %s = rel %s;" % (name, old.name))
        self.declare(name, 'pair')

    # A choice of an int, a string or nothing, read through match.
    def decl_choice(self):
        name = self.fresh("e")
        form = self.rng.choice([("E::A(1)", ".a(1)"),
                                ('E::B(String::from("x"))',
                                 '.b(std2::string("x"))'),
                                ("E::C", ".c")])
        self.emit("let mut %s = %s;" % (name, form[0]),
                  "E %s = %s;" % (name, form[1]))
        self.declare(name, 'enum')

    def match_choice(self):
        v = self.one('enum')
        if not v:
            return False
        self.emit("sink += match &%s { E::A(n) => *n, E::B(t) => t.len() as i32, "
                  "E::C => 0 };" % v.name,
                  "sink += match (%s) -> int { .a(^const n) => *n; "
                  ".b(^const t) => static_cast<int>(t.size()); .c => 0; };"
                  % v.name)

    # A borrow of the payload leaves the match.
    def match_choice_borrow(self):
        v, other = self.one('enum'), self.shared_value()
        if not v or not other:
            return False
        name = self.fresh("r")
        self.emit("let mut %s = match &%s { E::A(n) => n, _ => %s };" %
                  (name, v.name, other[0]),
                  "const int^ %s = match (%s) -> const int^ "
                  "{ .a(^const n) => n; _ => %s; };" % (name, v.name, other[1]))
        self.declare(name, 'shr')

    def change_choice(self):
        v = self.one('enum')
        if not v:
            return False
        if self.rng.random() < 0.5:
            self.emit("%s = E::A(4);" % v.name, "%s = .a(4);" % v.name)
        else:
            name = self.fresh("e")
            self.emit("let mut %s = %s;" % (name, v.name),
                      "E %s = rel %s;" % (name, v.name))
            self.declare(name, 'enum')

    # A generic struct instantiated with a borrow.
    def decl_wrap(self):
        src = self.shared_value()
        if not src:
            return False
        name = self.fresh("u")
        self.emit("let mut %s = W { v: %s };" % (name, src[0]),
                  "W<const int^> %s{%s};" % (name, src[1]))
        self.declare(name, 'wrap')

    def use_wrap(self):
        v = self.one('wrap')
        if not v:
            return False
        self.emit("sink += *%s.v;" % v.name, "sink += *%s.v;" % v.name)

    # Cells: written through a shared borrow.
    def decl_cell(self):
        name = self.fresh("i")
        self.emit("let mut %s = Cell::new(1);" % name,
                  "std2::cell<int> %s(1);" % name)
        self.declare(name, 'cell')

    def use_cell(self):
        v = self.one('cell') if self.rng.random() < 0.5 else self.one('cref')
        if not v:
            return False
        if self.rng.random() < 0.5:
            self.emit("%s.set(2);" % v.name, "%s.set(2);" % v.name)
        else:
            self.emit("sink += %s.get();" % v.name, "sink += %s.get();" % v.name)

    def borrow_cell(self):
        v = self.one('cell')
        if not v:
            return False
        if self.rng.random() < 0.7:
            name = self.fresh("j")
            self.emit("let mut %s = &%s;" % (name, v.name),
                      "const std2::cell<int>^ %s = ^const %s;" % (name, v.name))
            self.declare(name, 'cref')
        else:
            name = self.fresh("i")
            self.emit("let mut %s = %s;" % (name, v.name),
                      "std2::cell<int> %s = rel %s;" % (name, v.name))
            self.declare(name, 'cell')

    # Reference-counted ints: a copy shares the value.
    def decl_rc(self):
        name = self.fresh("a")
        self.emit("let mut %s = Rc::new(1);" % name, "std2::rc<int> %s(1);" % name)
        self.declare(name, 'rc')

    def use_rc(self):
        v = self.one('rc')
        if not v:
            return False
        r = self.rng.random()
        if r < 0.35:
            name = self.fresh("a")
            self.emit("let mut %s = %s.clone();" % (name, v.name),
                      "std2::rc<int> %s = cpy %s;" % (name, v.name))
            self.declare(name, 'rc')
        elif r < 0.65:
            self.emit("sink += *%s;" % v.name, "sink += *%s;" % v.name)
        else:
            name = self.fresh("r")
            self.emit("let mut %s = &*%s;" % (name, v.name),
                      "const int^ %s = ^const *%s;" % (name, v.name))
            self.declare(name, 'shr')

    # An object destroyed before the end of its scope.
    def explicit_drop(self):
        kinds = ['str', 'box', 'vec', 'rc', 'pair', 'opt', 'enum', 'vref',
                 'map', 'dtor']
        vs = [v for k in kinds for v in self.visible(k)]
        if not vs:
            return False
        v = self.rng.choice(vs)
        self.emit("drop(%s);" % v.name, "drp %s;" % v.name)

    def reassign_mutable(self):
        v, p = self.one('mut'), self.place()
        if not v or not p:
            return False
        self.emit("%s = &mut %s;" % (v.name, p[0]),
                  "%s = ^mut %s;" % (v.name, p[1]))

    # A struct that holds a mutable borrow.
    def decl_mview(self):
        p = self.place()
        if not p:
            return False
        name = self.fresh("h")
        self.emit("let mut %s = M { p: &mut %s };" % (name, p[0]),
                  "M %s{^mut %s};" % (name, p[1]))
        self.declare(name, 'mview')

    # An optional borrow.
    def decl_optional_borrow(self):
        src = self.shared_value()
        if not src:
            return False
        name = self.fresh("y")
        self.emit("let mut %s: Option<&i32> = Some(%s);" % (name, src[0]),
                  "std2::optional<const int^> %s = .some(%s);" % (name, src[1]))
        self.declare(name, 'oref')

    def use_optional_borrow(self):
        v = self.one('oref')
        if not v:
            return False
        r = self.rng.random()
        if r < 0.5:
            self.emit("sink += match %s { Some(r) => *r, None => 0 };" % v.name,
                      "sink += match (%s) -> int { .some(r) => *r; .none => 0; };"
                      % v.name)
        elif r < 0.7:
            self.emit("%s = None;" % v.name, "%s = .none;" % v.name)
        else:
            src = self.shared_value()
            if not src:
                return False
            self.emit("%s = Some(%s);" % (v.name, src[0]),
                      "%s = .some(%s);" % (v.name, src[1]))

    # Leaving a loop or the function early.
    def early_exit(self):
        if self.depth == 0:
            return False
        if self.loops and self.rng.random() < 0.6:
            word = self.rng.choice(["break", "continue"])
            self.emit("if cond() { %s; }" % word, "if (cond()) { %s; }" % word)
        else:
            self.emit("if cond() { return sink; }",
                      "if (cond()) { return sink; }")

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
            self.loops += 1
            self.body(n)
            self.loops -= 1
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
    ap.add_argument("--size", type=int, default=14)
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
