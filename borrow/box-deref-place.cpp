// `*b` and `b->` on a std2::box are places, as for Rust's Box: the value is
// an owned part of the box, so borrows of different parts of it are
// disjoint, a borrow reached through a borrow the box holds doesn't borrow
// the box, and dropping, relocating or assigning the box conflicts with
// borrows of its value.
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct P { int x; int y; };

void disjoint_members(std2::box<P> b) safe {
  int^ a = ^(mut b)->x;
  int^ c = ^(*mut b).y;
  *a = 1;
  *c = 2;
}

void read_while_shared(std2::box<P> b) safe {
  const int^ a = ^const b->x;
  int z = b->y + (*b).x + *a;
}

auto through_held_borrow/(a)(std2::box<int^/a> b) safe -> int^/a {
  return ^**mut b;
}

void same_member(std2::box<P> b) safe {
  int^ a = ^(mut b)->x; // expected-note {{mutable borrow of 'b->x' created here}}
  int^ c = ^(*mut b).x; // expected-error {{cannot mutably borrow 'b->x' while it is mutably borrowed}}
  *a = 1; // expected-note {{borrow later used here, through 'a'}}
  *c = 2;
}

void drop_while_borrowed(std2::box<P> b) safe {
  int^ a = ^(mut b)->x; // expected-note {{mutable borrow of 'b->x' created here}}
  drp b; // expected-error {{cannot drop 'b' while it is mutably borrowed}}
  *a = 1; // expected-note {{borrow later used here, through 'a'}}
}

void assign_while_borrowed(std2::box<P> b) safe {
  const int^ a = ^const b->x; // expected-note {{shared borrow of 'b->x' created here}}
  b = std2::box<P>(P{1, 2}); // expected-error {{cannot write to 'b' while it is borrowed}}
  int z = *a; // expected-note {{borrow later used here, through 'a'}}
}

void use_after_relocation(std2::box<P> b) safe {
  std2::box<P> d = rel b; // expected-note {{'b' relocated here}}
  int z = b->x; // expected-error {{cannot use 'b' of type 'std2::box<P>' after it was relocated}}
}

auto escape/(a)(std2::box<int> b) safe -> int^/a {
  return ^*mut b; // expected-error {{cannot drop 'b' while it is mutably borrowed}} \
                  // expected-note {{mutable borrow of '*b' created here}}
}
