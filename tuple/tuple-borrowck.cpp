// Borrow checking and initialization through tuple elements: each element
// is a field of the tuple, so borrows and relocations of different elements
// are independent, and a whole-tuple access conflicts with all of them.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Box { int v; ~Box(); };

void f(int);
void use((int, int));

void disjoint_elements((int, int) t) {
  int^ a = ^t.0;
  int^ b = ^t.1;
  *a = 1;
  *b = 2;
}

void same_element((int, int) t) {
  int^ a = ^t.0; // expected-note {{mutable borrow of 't.0' created here}}
  f(t.0); // expected-error {{cannot read 't.0' while it is mutably borrowed}}
  *a = 1; // expected-note {{borrow later used here, through 'a'}}
}

void whole_tuple((int, int) t) {
  int^ a = ^t.1; // expected-note {{mutable borrow of 't.1' created here}}
  use(t); // expected-error {{cannot read 't' while it is mutably borrowed}}
  *a = 1; // expected-note {{borrow later used here, through 'a'}}
}

// Relocating one element leaves the other usable.
void relocate_element((Box, Box) t) {
  Box b = rel t.0; // expected-note {{'t.0' relocated here}}
  f(t.1.v);
  f(t.0.v); // expected-error {{cannot use 't.0.v' of type 'int' after it was relocated}}
}

// Building a tuple from a borrow keeps the loan alive in the tuple.
void tuple_holds_borrow(int x) {
  auto t = (^x, 1); // expected-note {{mutable borrow of 'x' created here}}
  f(x); // expected-error {{cannot read 'x' while it is mutably borrowed}}
  *t.0 = 2; // expected-note {{borrow later used here, through 't'}}
}
