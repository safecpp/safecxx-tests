// Borrow checking and initialization through '[T; N]': an element with a
// constant index is an owned place, so borrows and relocations of
// different elements are independent; a whole-array access conflicts with
// a borrow of any element.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Box { int v; ~Box(); };

void f(int);
void use([int; 2]);

void disjoint([int; 2] a) {
  int^ x = ^a[0];
  int^ y = ^a[1];
  *x = 1;
  *y = 2;
}

void same_element([int; 2] a) {
  int^ x = ^a[0]; // expected-note {{mutable borrow of 'a.__elems[0]' created here}}
  f(a[0]); // expected-error {{cannot read 'a.__elems[0]' while it is mutably borrowed}}
  *x = 1; // expected-note {{borrow later used here, through 'x'}}
}

void whole([int; 2] a) {
  int^ x = ^a[1]; // expected-note {{mutable borrow of 'a.__elems[1]' created here}}
  use(a); // expected-error {{cannot read 'a' while it is mutably borrowed}}
  *x = 1; // expected-note {{borrow later used here, through 'x'}}
}

void relocate_element([Box; 2] a) {
  Box b = rel a[0]; // expected-note {{'a' relocated here}}
  f(a[1].v);
  f(a[0].v); // expected-error {{cannot use 'a.__elems[0].v' of type 'int' after it was relocated}}
}
