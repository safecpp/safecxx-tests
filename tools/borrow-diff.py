#!/usr/bin/env python3
"""Differential test of the Safe C++ borrow checker against rustc.

Generates small random programs of owned values (ints, structs, strings,
vectors, boxes, optionals, maps), borrows and reborrows of them, slices,
structs that hold a shared or mutable borrow (with and without a destructor,
generic or not), choices, cells, reference-counted values, vectors and
optionals of borrows, writes, reads, whole and partial moves, explicit
drops, generic and lifetime-constrained calls, member functions of plain,
lifetime-carrying and generic structs, functions that take and return
structs with lifetimes, the guards of a checked cell, closures that capture
a borrow or own a mutable one, interfaces and generic functions constrained
by them, a shared borrow of a struct that holds a mutable borrow, atomically
counted values, mutexes and their guards, threads and what they are given,
iteration over two vectors at once and one after the other, structs in
structs, tuples, arrays, conditional expressions that choose between two
borrows or two places, moves of a struct that holds a mutable borrow, values
that may and may not be sent to a thread, match, iteration, blocks, branches,
loops and early exits; writes each one in Rust and in Safe C++; and asks both
compilers whether it is accepted. Nothing that is
generated is ever run: rustc stops after its analysis (--emit=metadata) and
clang is given -fsyntax-only.

A program Rust rejects and Safe C++ accepts is a candidate soundness hole. A
program Rust accepts and Safe C++ rejects is a candidate false positive. Both
kinds are saved, as a .rs and a .cpp file with the two compilers' messages,
under the output directory. So is a program both reject when either gives an
error that is not a borrow, move, initialization or send error, since that
is a mistake in this generator and not an agreement; and a program both
reject for different kinds of error (one for a conflict between borrows, say,
and the other for a use of a moved object).

Only constructs with the same meaning in both languages are generated. In
particular a mutable borrow is never copied (Rust moves it, Safe C++
reborrows), only reborrowed explicitly; a vector of borrows is never dropped
explicitly (Rust's drop is a call that uses the borrows, 'drp' runs a
destructor that is declared not to); and a member function of an impl for a
struct with a lifetime is not called directly when its result is elided (the
result has the struct's lifetime in Safe C++, the lifetime of the borrow of
self in Rust); and only one element of an array is ever named (borrows of
different elements conflict in Rust and are disjoint in Safe C++).

The exit status is 1 if anything was saved, 0 otherwise.

Usage:
  borrow-diff.py --clang PATH [--rustc PATH] [--out DIR] [--count N]
                 [--seed N] [--jobs N] [--size N] [--minutes N]

With --minutes the script keeps taking batches of --count seeds until the
time has passed, printing a line after each batch. --size 0 varies the
number of statements with the seed, from 8 to 30.
"""

import argparse
import concurrent.futures
import os
import random
import re
import subprocess
import sys
import time

RUST_PRELUDE = """\
#![allow(warnings)]
use std::collections::BTreeMap;
use std::cell::Cell;
use std::cell::RefCell;
use std::rc::Rc;
struct S { a: i32, b: i32 }
struct V<'a> { p: &'a i32 }
struct P { n: String, m: String }
enum E { A(i32), B(String), C }
struct W<T> { v: T }
struct M<'a> { p: &'a mut i32 }
impl S {
    fn am(&mut self) -> &mut i32 { &mut self.a }
    fn ar(&self) -> &i32 { &self.a }
}
impl<'a> V<'a> {
    fn get(&self) -> &'a i32 { self.p }
    fn near(&self) -> &i32 { self.p }
    fn set(&mut self, x: &'a i32) { self.p = x; }
}
impl<T> W<T> {
    fn get(&self) -> &T { &self.v }
    fn set(&mut self, t: T) { self.v = t; }
    fn take(self) -> T { self.v }
}
fn mkv<'a>(x: &'a i32) -> V<'a> { V { p: x } }
fn getp<'a, 'b>(v: &'b V<'a>) -> &'a i32 { v.p }
fn setp<'a>(v: &mut V<'a>, x: &'a i32) { v.p = x; }
fn mkm<'a>(x: &'a mut i32) -> M<'a> { M { p: x } }
type AM = std::sync::Arc<std::sync::Mutex<i32>>;
fn work0(a: AM) { let mut g = a.lock().unwrap(); *g += 1; }
fn work1(a: AM, r: &i32) { let mut g = a.lock().unwrap(); *g += *r; }
trait Peek { fn look(&self) -> &i32; }
trait Poke { fn touch(&mut self) -> &mut i32; }
impl Peek for S { fn look(&self) -> &i32 { &self.a } }
impl Poke for S { fn touch(&mut self) -> &mut i32 { &mut self.b } }
impl<'a> Peek for V<'a> { fn look(&self) -> &i32 { self.p } }
impl Peek for i32 { fn look(&self) -> &i32 { self } }
fn look_of<T: Peek>(t: &T) -> &i32 { t.look() }
fn touch_of<T: Poke>(t: &mut T) -> &mut i32 { t.touch() }
struct D<'a> { p: &'a i32 }
impl<'a> Drop for D<'a> { fn drop(&mut self) {} }
fn ident<T>(x: T) -> T { x }
fn cond() -> bool { true }
fn pick<'a>(x: &'a i32, y: &'a i32) -> &'a i32 { if cond() { x } else { y } }
fn first<'a, 'b>(x: &'a i32, y: &'b i32) -> &'a i32 { x }
fn longer<'a: 'b, 'b>(x: &'a i32, y: &'b i32) -> &'b i32 { x }
fn idm<'a>(x: &'a mut i32) -> &'a mut i32 { x }
fn bump(x: &mut i32) { *x += 1; }
struct N { s: S, k: i32 }
fn workrc(r: Rc<i32>) {}
fn worka(a: std::sync::Arc<i32>) {}
fn workac(a: std::sync::Arc<Cell<i32>>) {}
pub fn test() -> i32 {
    let mut sink = 0i32;
"""
RUST_END = "    sink\n}\n"

CXX_PRELUDE = """\
#feature on safety
#include <std2/core.h>
#include <std2/sync.h>
struct S {
  int a; int b;
  int^ am(self^) safe { return ^self->a; }
  const int^ ar(const self^) safe { return ^const self->a; }
};
struct V/(a) {
  const int^/a p;
  const int^/a get(const self^) safe { return self->p; }
  const int^ near(const self^) safe { return self->p; }
  void set(self^, const int^/a x) safe { self->p = x; }
};
struct P { std2::string n; std2::string m; };
choice E { default c, a(int), b(std2::string) };
template<class T> struct W {
  T v;
  const T^ get(const self^) safe { return ^const self->v; }
  void set(self^, T t) safe { self->v = rel t; }
  T take(self) safe { return rel self.v; }
};
struct M/(a) { int^/a p; };
struct D/(a) { const int^/a p; ~D() safe {} };
template<class T> T ident(T x) safe { return rel x; }
bool cond() safe { return true; }
auto pick/(a)(const int^/a x, const int^/a y) safe -> const int^/a { if (cond()) return x; return y; }
auto first/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a { return x; }
auto longer/(a, b where a : b)(const int^/a x, const int^/b y) safe -> const int^/b { return x; }
auto idm/(a)(int^/a x) safe -> int^/a { return x; }
void bump(int^ x) safe { *x += 1; }
auto mkv/(a)(const int^/a x) safe -> V/a { return V{x}; }
auto getp/(a, b)(const V/a^/b v) safe -> const int^/a { return v->p; }
void setp/(a)(V/a^ v, const int^/a x) safe { v->p = x; }
auto mkm/(a)(int^/a x) safe -> M/a { return M{x}; }
using AM = std2::arc<std2::mutex<int>>;
void work0(AM a) safe { auto g = a->lock(); mut *g += 1; }
void work1(AM a, const int^ r) safe { auto g = a->lock(); mut *g += *r; }
interface peek { const int^ look(const self^) safe; };
interface poke { int^ touch(self^) safe; };
impl S : peek { const int^ look(const self^) safe override { return ^const self->a; } };
impl S : poke { int^ touch(self^) safe override { return ^self->b; } };
impl V : peek { const int^ look(const self^) safe override { return self->p; } };
impl int : peek { const int^ look(const self^) safe override { return self; } };
template<peek T> const int^ look_of(const T^ t) safe { return t.peek::look(); }
template<poke T> int^ touch_of(T^ t) safe { return mut t.poke::touch(); }
struct N { S s; int k; };
void workrc(std2::rc<int> r) safe {}
void worka(std2::arc<int> a) safe {}
void workac(std2::arc<std2::cell<int>> a) safe {}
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
        # 'wstr': the generic struct holding a string. 'rcell': a checked
        # cell of an int; 'guard', 'gmut': its shared and mutable guards.
        # 'fn': a closure that returns the int a captured borrow refers to;
        # 'fnr': one that returns the captured borrow. 'fnm': a closure that
        # writes through a mutable borrow moved into it. 'mref': a shared
        # borrow of a struct that holds a mutable borrow. 'arc': an
        # atomically counted int. 'arcm': an atomically counted mutex of an
        # int. 'mtx': a mutex of an int (its guard is a 'gmut'). 'thr': a
        # thread that was started. 'N': a struct with a struct member.
        # 'tup': a tuple of two ints. 'arr': an array of three ints.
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
            (3, self.struct_method), (3, self.call_mkv), (3, self.call_getp),
            (3, self.call_setp), (4, self.view_method), (4, self.wrap_method),
            (3, self.decl_wrap_string), (4, self.wrap_string_method),
            (2, self.call_mkm), (3, self.decl_ref_cell), (4, self.guard),
            (4, self.use_guard), (2, self.move_ref_cell),
            (3, self.decl_closure), (3, self.call_closure),
            (2, self.for_zip), (2, self.for_concat),
            (5, self.interface_call), (3, self.decl_mutable_closure),
            (3, self.call_mutable_closure), (3, self.borrow_mview),
            (4, self.use_mview_borrow),
            (3, self.decl_arc), (3, self.use_arc), (4, self.decl_mutex),
            (5, self.lock_mutex), (2, self.move_mutex), (4, self.spawn),
            (2, self.join),
            (3, self.decl_nested), (3, self.decl_tuple), (3, self.decl_array),
            (4, self.cond_shared), (4, self.cond_borrow), (3, self.cond_write),
            (3, self.cond_read), (4, self.cond_reborrow), (3, self.move_mview),
            (2, self.spawn_send),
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
    # With plain, the places reached through an overloaded operator (what a
    # box holds) are left out too: 'mut' before a conditional expression
    # does not reach an operator call in one of its operands.
    def place(self, for_write=False, plain=False):
        choices = []
        for v in self.visible('int'):
            choices.append((v.name, v.name))
        for v in self.visible('S'):
            if for_write and v.name in self.moved:
                continue
            for f in ('a', 'b'):
                choices.append(("%s.%s" % (v.name, f), "%s.%s" % (v.name, f)))
        for v in self.visible('mut') + ([] if plain else self.visible('box')):
            choices.append(("*" + v.name, "*" + v.name))
        for v in self.visible('N'):
            for f in ('s.a', 's.b', 'k'):
                choices.append(("%s.%s" % (v.name, f), "%s.%s" % (v.name, f)))
        for v in self.visible('tup'):
            for f in ('0', '1'):
                choices.append(("%s.%s" % (v.name, f), "%s.%s" % (v.name, f)))
        # One index only: borrows of different elements of an array conflict
        # in Rust and are disjoint in Safe C++, a difference that is by
        # design.
        for v in self.visible('arr'):
            choices.append(("%s[0]" % v.name, "%s[0]" % v.name))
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
                  "const int^ %s = %s.get(^const %s).or_panic();" %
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
        kinds = ['str', 'box', 'vec', 'rc', 'pair', 'opt', 'enum',
                 'map', 'dtor', 'wstr', 'rcell', 'guard', 'gmut', 'arc',
                 'arcm', 'mtx']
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

    # Member functions of a plain struct: a borrow of a member comes back.
    def struct_method(self):
        v = self.one('S')
        if not v:
            return False
        if self.rng.random() < 0.5:
            name = self.fresh("m")
            self.emit("let mut %s = %s.am();" % (name, v.name),
                      "int^ %s = mut %s.am();" % (name, v.name))
            self.declare(name, 'mut')
        else:
            name = self.fresh("r")
            self.emit("let mut %s = %s.ar();" % (name, v.name),
                      "const int^ %s = %s.ar();" % (name, v.name))
            self.declare(name, 'shr')

    # Functions that make, read and change a struct with a lifetime.
    def call_mkv(self):
        src = self.shared_value()
        if not src:
            return False
        name = self.fresh("c")
        self.emit("let mut %s = mkv(%s);" % (name, src[0]),
                  "V %s = mkv(%s);" % (name, src[1]))
        self.declare(name, 'view')

    def call_getp(self):
        v = self.one('view')
        if not v:
            return False
        name = self.fresh("r")
        self.emit("let mut %s = getp(&%s);" % (name, v.name),
                  "const int^ %s = getp(^const %s);" % (name, v.name))
        self.declare(name, 'shr')

    def call_setp(self):
        v, src = self.one('view'), self.shared_value()
        if not v or not src:
            return False
        self.emit("setp(&mut %s, %s);" % (v.name, src[0]),
                  "setp(^mut %s, %s);" % (v.name, src[1]))

    # Member functions of a struct with a lifetime: 'get' returns the borrow
    # it holds, 'near' one that lasts only as long as the struct is borrowed.
    def view_method(self):
        v = self.one('view')
        if not v:
            return False
        r = self.rng.random()
        if r < 0.7:
            fn = "get" if r < 0.35 else "near"
            name = self.fresh("r")
            self.emit("let mut %s = %s.%s();" % (name, v.name, fn),
                      "const int^ %s = %s.%s();" % (name, v.name, fn))
            self.declare(name, 'shr')
        else:
            src = self.shared_value()
            if not src:
                return False
            self.emit("%s.set(%s);" % (v.name, src[0]),
                      "mut %s.set(%s);" % (v.name, src[1]))

    # Member functions of the generic struct, instantiated with a borrow.
    def wrap_method(self):
        v = self.one('wrap')
        if not v:
            return False
        r = self.rng.random()
        if r < 0.4:
            name = self.fresh("r")
            self.emit("let mut %s = *%s.get();" % (name, v.name),
                      "const int^ %s = *%s.get();" % (name, v.name))
            self.declare(name, 'shr')
        elif r < 0.7:
            src = self.shared_value()
            if not src:
                return False
            self.emit("%s.set(%s);" % (v.name, src[0]),
                      "mut %s.set(%s);" % (v.name, src[1]))
        else:
            name = self.fresh("r")
            self.emit("let mut %s = %s.take();" % (name, v.name),
                      "const int^ %s = (rel %s).take();" % (name, v.name))
            self.declare(name, 'shr')

    # The generic struct instantiated with an owned string.
    def decl_wrap_string(self):
        old = self.one('str')
        if not old:
            return False
        name = self.fresh("z")
        self.emit("let mut %s = W { v: %s };" % (name, old.name),
                  "W<std2::string> %s{rel %s};" % (name, old.name))
        self.declare(name, 'wstr')

    def wrap_string_method(self):
        v = self.one('wstr')
        if not v:
            return False
        r = self.rng.random()
        if r < 0.4:
            name = self.fresh("q")
            self.emit("let mut %s = %s.get();" % (name, v.name),
                      "const std2::string^ %s = %s.get();" % (name, v.name))
            self.declare(name, 'sref')
        elif r < 0.7:
            self.emit('%s.set(String::from("d"));' % v.name,
                      'mut %s.set(std2::string("d"));' % v.name)
        else:
            name = self.fresh("t")
            self.emit("let mut %s = %s.take();" % (name, v.name),
                      "std2::string %s = (rel %s).take();" % (name, v.name))
            self.declare(name, 'str')

    def call_mkm(self):
        p = self.place()
        if not p:
            return False
        name = self.fresh("h")
        self.emit("let mut %s = mkm(&mut %s);" % (name, p[0]),
                  "M %s = mkm(^mut %s);" % (name, p[1]))
        self.declare(name, 'mview')

    # A checked cell and its guards. A guard holds a borrow of the cell and
    # has a destructor; what it hands out is a borrow of the guard.
    def decl_ref_cell(self):
        name = self.fresh("f")
        self.emit("let mut %s = RefCell::new(1);" % name,
                  "std2::ref_cell<int> %s(1);" % name)
        self.declare(name, 'rcell')

    def guard(self):
        v = self.one('rcell')
        if not v:
            return False
        name = self.fresh("g")
        if self.rng.random() < 0.5:
            self.emit("let mut %s = %s.borrow();" % (name, v.name),
                      "auto %s = %s.borrow();" % (name, v.name))
            self.declare(name, 'guard')
        else:
            self.emit("let mut %s = %s.borrow_mut();" % (name, v.name),
                      "auto %s = %s.borrow_mut();" % (name, v.name))
            self.declare(name, 'gmut')

    def use_guard(self):
        r = self.rng.random()
        if r < 0.3 and self.visible('guard'):
            v = self.one('guard')
            self.emit("sink += *%s;" % v.name, "sink += *%s;" % v.name)
        elif r < 0.55 and self.visible('guard'):
            v = self.one('guard')
            name = self.fresh("r")
            self.emit("let mut %s = &*%s;" % (name, v.name),
                      "const int^ %s = *%s;" % (name, v.name))
            self.declare(name, 'shr')
        elif r < 0.8 and self.visible('gmut'):
            v = self.one('gmut')
            self.emit("*%s = 3;" % v.name, "mut *%s = 3;" % v.name)
        elif self.visible('gmut'):
            v = self.one('gmut')
            name = self.fresh("m")
            self.emit("let mut %s = &mut *%s;" % (name, v.name),
                      "int^ %s = *mut %s;" % (name, v.name))
            self.declare(name, 'mut')
        else:
            return False

    def move_ref_cell(self):
        old = self.one('rcell')
        if not old:
            return False
        name = self.fresh("f")
        self.emit("let mut %s = %s;" % (name, old.name),
                  "std2::ref_cell<int> %s = rel %s;" % (name, old.name))
        self.declare(name, 'rcell')

    # Closures that capture a copy of a shared borrow.
    def decl_closure(self):
        v = self.one('shr')
        if not v:
            return False
        name = self.fresh("n")
        if self.rng.random() < 0.5:
            self.emit("let mut %s = move || *%s;" % (name, v.name),
                      "auto %s = [%s]() safe { return *%s; };" %
                      (name, v.name, v.name))
            self.declare(name, 'fn')
        else:
            self.emit("let mut %s = move || %s;" % (name, v.name),
                      "auto %s = [%s]() safe { return %s; };" %
                      (name, v.name, v.name))
            self.declare(name, 'fnr')

    def call_closure(self):
        if self.rng.random() < 0.5 and self.visible('fn'):
            v = self.one('fn')
            self.emit("sink += %s();" % v.name, "sink += %s();" % v.name)
        elif self.visible('fnr'):
            v = self.one('fnr')
            name = self.fresh("r")
            self.emit("let mut %s = %s();" % (name, v.name),
                      "const int^ %s = %s();" % (name, v.name))
            self.declare(name, 'shr')
        else:
            return False

    # Iteration over two vectors at once: both stay borrowed.
    def for_zip(self):
        a, b = self.one('vec'), self.one('vec')
        if not a or not b or self.depth >= 3:
            return False
        pair, x, y = self.fresh("zp"), self.fresh("e"), self.fresh("e")
        self.open("for mut %s in %s.iter().zip(%s.iter()) {" %
                  (pair, a.name, b.name),
                  "for (std2::pair<const int^, const int^> %s : "
                  "std2::views::zip(%s.iter(), %s.iter())) {" %
                  (pair, a.name, b.name))
        self.emit("let mut %s = %s.0;" % (x, pair),
                  "const int^ %s = %s.first;" % (x, pair))
        self.emit("let mut %s = %s.1;" % (y, pair),
                  "const int^ %s = %s.second;" % (y, pair))
        self.declare(x, 'shr')
        self.declare(y, 'shr')
        self.loops += 1
        self.body(self.rng.randrange(1, 4))
        self.loops -= 1
        self.close()

    # Iteration over one vector, then another.
    def for_concat(self):
        a, b = self.one('vec'), self.one('vec')
        if not a or not b or self.depth >= 3:
            return False
        name = self.fresh("e")
        self.open("for mut %s in %s.iter().chain(%s.iter()) {" %
                  (name, a.name, b.name),
                  "for (const int^ %s : std2::views::concat(%s.iter(), "
                  "%s.iter())) {" % (name, a.name, b.name))
        self.declare(name, 'shr')
        self.loops += 1
        self.body(self.rng.randrange(1, 4))
        self.loops -= 1
        self.close()

    # Calls through an interface, on the object and in a generic function.
    def interface_call(self):
        r = self.rng.random()
        if r < 0.3:
            v = self.one('S')
            if not v:
                return False
            name = self.fresh("m")
            if self.rng.random() < 0.5:
                self.emit("let mut %s = %s.touch();" % (name, v.name),
                          "int^ %s = mut %s.poke::touch();" % (name, v.name))
            else:
                self.emit("let mut %s = touch_of(&mut %s);" % (name, v.name),
                          "int^ %s = touch_of(^mut %s);" % (name, v.name))
            self.declare(name, 'mut')
            return
        vs = self.visible('S') + self.visible('view') + self.visible('int')
        if not vs:
            return False
        v = self.rng.choice(vs)
        name = self.fresh("r")
        # The struct with a lifetime is only read through the generic
        # function: the elided result of its impl has the struct's lifetime
        # in Safe C++ and the lifetime of the borrow of self in Rust.
        if v.kind != 'view' and self.rng.random() < 0.5:
            self.emit("let mut %s = %s.look();" % (name, v.name),
                      "const int^ %s = %s.peek::look();" % (name, v.name))
        else:
            self.emit("let mut %s = look_of(&%s);" % (name, v.name),
                      "const int^ %s = look_of(^const %s);" % (name, v.name))
        self.declare(name, 'shr')

    # A closure that owns a mutable borrow and writes through it: it is
    # called through a mutable borrow of itself.
    def decl_mutable_closure(self):
        v = self.one('mut')
        if not v:
            return False
        name = self.fresh("n")
        self.emit("let mut %s = move || { *%s += 1; };" % (name, v.name),
                  "auto %s = [k = rel %s]() mutable safe { *k += 1; };" %
                  (name, v.name))
        self.declare(name, 'fnm')

    def call_mutable_closure(self):
        v = self.one('fnm')
        if not v:
            return False
        self.emit("%s();" % v.name, "mut %s();" % v.name)

    # A shared borrow of a struct that holds a mutable borrow: what the
    # mutable borrow refers to can be read through it and not changed.
    def borrow_mview(self):
        v = self.one('mview')
        if not v:
            return False
        name = self.fresh("hr")
        self.emit("let mut %s = &%s;" % (name, v.name),
                  "const M^ %s = ^const %s;" % (name, v.name))
        self.declare(name, 'mref')

    def use_mview_borrow(self):
        v = self.one('mref')
        if not v:
            return False
        r = self.rng.random()
        if r < 0.45:
            self.emit("sink += *%s.p;" % v.name, "sink += *%s->p;" % v.name)
        elif r < 0.85:
            name = self.fresh("r")
            self.emit("let mut %s = &*%s.p;" % (name, v.name),
                      "const int^ %s = ^const *%s->p;" % (name, v.name))
            self.declare(name, 'shr')
        elif r < 0.93:
            self.emit("*%s.p = 6;" % v.name, "mut *%s->p = 6;" % v.name)
        else:
            name = self.fresh("m")
            self.emit("let mut %s = &mut *%s.p;" % (name, v.name),
                      "int^ %s = ^mut *%s->p;" % (name, v.name))
            self.declare(name, 'mut')

    # Atomically counted ints: as 'rc', and what a thread may be given.
    def decl_arc(self):
        name = self.fresh("aa")
        self.emit("let mut %s = std::sync::Arc::new(1);" % name,
                  "std2::arc<int> %s(1);" % name)
        self.declare(name, 'arc')

    def use_arc(self):
        v = self.one('arc')
        if not v:
            return False
        r = self.rng.random()
        if r < 0.35:
            name = self.fresh("aa")
            self.emit("let mut %s = %s.clone();" % (name, v.name),
                      "std2::arc<int> %s = cpy %s;" % (name, v.name))
            self.declare(name, 'arc')
        elif r < 0.6:
            self.emit("sink += *%s;" % v.name, "sink += *%s;" % v.name)
        else:
            name = self.fresh("r")
            self.emit("let mut %s = &*%s;" % (name, v.name),
                      "const int^ %s = ^const *%s;" % (name, v.name))
            self.declare(name, 'shr')

    # Mutexes, alone and shared through an atomic count. A guard borrows
    # the mutex (through the count, when there is one).
    def decl_mutex(self):
        if self.rng.random() < 0.5:
            name = self.fresh("mx")
            self.emit("let mut %s = std::sync::Mutex::new(3);" % name,
                      "std2::mutex<int> %s(3);" % name)
            self.declare(name, 'mtx')
            return
        old = self.one('arcm')
        name = self.fresh("am")
        if old and self.rng.random() < 0.5:
            self.emit("let mut %s = %s.clone();" % (name, old.name),
                      "AM %s = cpy %s;" % (name, old.name))
        else:
            self.emit("let mut %s: AM = std::sync::Arc::new("
                      "std::sync::Mutex::new(1));" % name,
                      "AM %s(std2::mutex<int>(1));" % name)
        self.declare(name, 'arcm')

    def lock_mutex(self):
        vs = self.visible('mtx') + self.visible('arcm')
        if not vs:
            return False
        v = self.rng.choice(vs)
        name = self.fresh("g")
        self.emit("let mut %s = %s.lock().unwrap();" % (name, v.name),
                  "auto %s = %s%slock();" %
                  (name, v.name, "." if v.kind == 'mtx' else "->"))
        self.declare(name, 'gmut')

    def move_mutex(self):
        vs = self.visible('mtx') + self.visible('arcm')
        if not vs:
            return False
        old = self.rng.choice(vs)
        if old.kind == 'mtx':
            name = self.fresh("mx")
            self.emit("let mut %s = %s;" % (name, old.name),
                      "std2::mutex<int> %s = rel %s;" % (name, old.name))
        else:
            name = self.fresh("am")
            self.emit("let mut %s = %s;" % (name, old.name),
                      "AM %s = rel %s;" % (name, old.name))
        self.declare(name, old.kind)

    # Threads: what one is given must own its data, so a borrow of a local
    # is never accepted.
    def spawn(self):
        v = self.one('arcm')
        if not v:
            return False
        name = self.fresh("th")
        r = self.rng.random()
        if r < 0.45:
            self.emit("let mut %s = std::thread::spawn("
                      "{ let a = %s.clone(); move || work0(a) });" %
                      (name, v.name),
                      "std2::thread %s(work0, cpy %s);" % (name, v.name))
        elif r < 0.75:
            self.emit("let mut %s = std::thread::spawn(move || work0(%s));" %
                      (name, v.name),
                      "std2::thread %s(work0, rel %s);" % (name, v.name))
        else:
            src = self.shared_value()
            if not src:
                return False
            self.emit("let mut %s = std::thread::spawn("
                      "{ let a = %s.clone(); let r = %s; "
                      "move || work1(a, r) });" % (name, v.name, src[0]),
                      "std2::thread %s(work1, cpy %s, %s);" %
                      (name, v.name, src[1]))
        self.declare(name, 'thr')

    def join(self):
        v = self.one('thr')
        if not v:
            return False
        self.emit("%s.join().unwrap();" % v.name, "(rel %s).join();" % v.name)

    # Aggregates whose parts are places: a struct in a struct, a tuple and
    # an array.
    def decl_nested(self):
        name = self.fresh("n")
        self.emit("let mut %s = N { s: S { a: 1, b: 2 }, k: 3 };" % name,
                  "N %s{S{1, 2}, 3};" % name)
        self.declare(name, 'N')

    def decl_tuple(self):
        name = self.fresh("t")
        self.emit("let mut %s = (1, 2);" % name,
                  "(int, int) %s = (1, 2);" % name)
        self.declare(name, 'tup')

    def decl_array(self):
        name = self.fresh("q")
        self.emit("let mut %s = [1, 2, 3];" % name,
                  "[int; 3] %s{1, 2, 3};" % name)
        self.declare(name, 'arr')

    # Conditional expressions. One that chooses between two borrows reads
    # the one it chose; a borrow of one that chooses between two places
    # borrows both.
    def cond_shared(self):
        a, b = self.shared_value(), self.shared_value()
        if not a or not b:
            return False
        name = self.fresh("r")
        self.emit("let mut %s = if cond() { %s } else { %s };" %
                  (name, a[0], b[0]),
                  "const int^ %s = cond() ? %s : %s;" % (name, a[1], b[1]))
        self.declare(name, 'shr')

    def cond_borrow(self):
        shared = self.rng.random() < 0.5
        p, q = self.place(plain=not shared), self.place(plain=not shared)
        if not p or not q:
            return False
        if shared:
            name = self.fresh("r")
            self.emit("let mut %s = if cond() { &%s } else { &%s };" %
                      (name, p[0], q[0]),
                      "const int^ %s = ^const (cond() ? %s : %s);" %
                      (name, p[1], q[1]))
            self.declare(name, 'shr')
        else:
            name = self.fresh("m")
            self.emit("let mut %s = if cond() { &mut %s } else { &mut %s };" %
                      (name, p[0], q[0]),
                      "int^ %s = ^mut (cond() ? %s : %s);" %
                      (name, p[1], q[1]))
            self.declare(name, 'mut')

    def cond_write(self):
        p = self.place(for_write=True, plain=True)
        q = self.place(for_write=True, plain=True)
        if not p or not q:
            return False
        val = self.rng.randrange(10)
        self.emit("*(if cond() { &mut %s } else { &mut %s }) = %d;" %
                  (p[0], q[0], val),
                  "mut (cond() ? %s : %s) = %d;" % (p[1], q[1], val))

    def cond_read(self):
        p, q = self.place(), self.place()
        if not p or not q:
            return False
        self.emit("sink += if cond() { %s } else { %s };" % (p[0], q[0]),
                  "sink += cond() ? %s : %s;" % (p[1], q[1]))

    # Reading a mutable borrow out of one of two variables reborrows what
    # the chosen one refers to.
    def cond_reborrow(self):
        a, b = self.one('mut'), self.one('mut')
        if not a or not b:
            return False
        name = self.fresh("m")
        self.emit("let mut %s = if cond() { &mut *%s } else { &mut *%s };" %
                  (name, a.name, b.name),
                  "int^ %s = cond() ? %s : %s;" % (name, a.name, b.name))
        self.declare(name, 'mut')

    # A struct that holds a mutable borrow is moved, never copied.
    def move_mview(self):
        old = self.one('mview')
        if not old:
            return False
        name = self.fresh("h")
        self.emit("let mut %s = %s;" % (name, old.name),
                  "M %s = rel %s;" % (name, old.name))
        self.declare(name, 'mview')

    # What a thread is given must be safe to send: a counted value that is
    # not atomically counted, or an atomically counted cell, is rejected.
    def spawn_send(self):
        name = self.fresh("th")
        r = self.rng.random()
        if r < 0.35:
            v = self.one('rc')
            if not v:
                return False
            self.emit("let mut %s = std::thread::spawn(move || workrc(%s));" %
                      (name, v.name),
                      "std2::thread %s(workrc, rel %s);" % (name, v.name))
        elif r < 0.75:
            v = self.one('arc')
            if not v:
                return False
            self.emit("let mut %s = std::thread::spawn("
                      "{ let a = %s.clone(); move || worka(a) });" %
                      (name, v.name),
                      "std2::thread %s(worka, cpy %s);" % (name, v.name))
        else:
            ac = self.fresh("ac")
            self.emit("let mut %s = std::sync::Arc::new(Cell::new(1)); "
                      "let mut %s = std::thread::spawn(move || workac(%s));" %
                      (ac, name, ac),
                      "std2::arc<std2::cell<int>> %s(std2::cell<int>(1)); "
                      "std2::thread %s(workac, rel %s);" % (ac, name, ac))
        self.declare(name, 'thr')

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


# The errors a generated program may have: those of the borrow checker and of
# the analysis of moved and uninitialized objects. Any other error means the
# generator wrote something that is not a valid program in that language, so
# the two rejections say nothing about each other.
RUST_CODE = re.compile(r"^error\[(E\d+)\]", re.M)
RUST_BORROW = re.compile(
    r"E0381|E0382|E0499|E0502|E0503|E0505|E0506|E0594|E0596|E0597|E0713|"
    r"E0716|E0277")
CXX_ERROR = re.compile(r"error: (.*)")
CXX_SEND = "no matching constructor for initialization of 'std2::thread'"
CXX_BORROW = re.compile(
    r"borrow|relocat|goes out of scope|uninitialized|lifetime|"
    r"cannot (assign|drop|use|move)|holds no value|moved|" + CXX_SEND)

# The kind of each error, to compare what the two compilers object to: a
# conflict between borrows or a borrow that outlives its object ('borrow'),
# a use of an object that has no value ('init'), a change through a shared
# borrow ('shared'), and a value that cannot be given to a thread ('send').
RUST_KIND = {
    "E0381": "init", "E0382": "init",
    "E0499": "borrow", "E0502": "borrow", "E0503": "borrow",
    "E0505": "borrow", "E0506": "borrow", "E0597": "borrow",
    "E0713": "borrow", "E0716": "borrow",
    "E0594": "shared", "E0596": "shared", "E0277": "send",
}


def rust_kinds(output):
    return {RUST_KIND.get(code, "other") for code in RUST_CODE.findall(output)}


def cxx_kinds(output):
    kinds = set()
    for message in CXX_ERROR.findall(output):
        if CXX_SEND in message:
            kinds.add("send")
        elif "reached through a shared borrow" in message:
            kinds.add("shared")
        elif re.search(r"while it is|goes out of scope|lifetime", message):
            kinds.add("borrow")
        else:
            kinds.add("init")
    return kinds


def borrow_errors_only(output, error, allowed):
    found = error.findall(output)
    return bool(found) and all(allowed.search(e) for e in found)


def check(args, seed):
    rng = random.Random(seed)
    # With --size 0 the length varies with the seed.
    size = args.size if args.size else 8 + seed % 23
    rust, cxx = Generator(rng, size).program()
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
    if rust_ok == cxx_ok and (rust_ok or (borrow_errors_only(out_rust, RUST_CODE,
                                                             RUST_BORROW)
                                          and borrow_errors_only(out_cxx,
                                                                 CXX_ERROR,
                                                                 CXX_BORROW))):
        if rust_ok or rust_kinds(out_rust) & cxx_kinds(out_cxx):
            os.remove(rs)
            os.remove(cpp)
            return ("accept" if rust_ok else "reject"), seed
        kind = "kind"
    else:
        kind = ("other" if rust_ok == cxx_ok else
                "unsound" if cxx_ok else "strict")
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
    ap.add_argument("--size", type=int, default=14,
                    help="statements per program; 0 varies it with the seed")
    ap.add_argument("--minutes", type=float, default=0,
                    help="keep taking batches of --count seeds for this long")
    args = ap.parse_args()
    for d in ("work", "unsound", "strict", "other", "kind"):
        os.makedirs(os.path.join(args.out, d), exist_ok=True)
    totals = {"accept": 0, "reject": 0, "unsound": [], "strict": [],
              "other": [], "kind": []}
    deadline = time.monotonic() + args.minutes * 60
    first, programs = args.seed, 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        while True:
            for kind, seed in pool.map(lambda s: check(args, s),
                                       range(first, first + args.count)):
                if kind in ("accept", "reject"):
                    totals[kind] += 1
                else:
                    totals[kind].append(seed)
            first += args.count
            programs += args.count
            if time.monotonic() >= deadline:
                break
            print("... %d programs, next seed %d: %d accepted, %d rejected, "
                  "%d saved" % (programs, first, totals["accept"],
                                totals["reject"],
                                sum(len(totals[k]) for k in
                                    ("unsound", "strict", "other", "kind"))),
                  flush=True)
    print("programs: %d" % programs)
    print("both accept: %d" % totals["accept"])
    print("both reject: %d" % totals["reject"])
    print("Rust rejects, Safe C++ accepts (candidate hole): %d %s" %
          (len(totals["unsound"]), totals["unsound"][:40]))
    print("Rust accepts, Safe C++ rejects (candidate false positive): %d %s" %
          (len(totals["strict"]), totals["strict"][:40]))
    print("both reject, one for a reason that is not a borrow error: %d %s" %
          (len(totals["other"]), totals["other"][:40]))
    print("both reject, for different kinds of error: %d %s" %
          (len(totals["kind"]), totals["kind"][:40]))
    return 1 if any(totals[k] for k in
                    ("unsound", "strict", "other", "kind")) else 0


if __name__ == "__main__":
    sys.exit(main())
