// Borrow checking through aggregate patterns: a binding names the element
// it matches, so a borrow of a binding is a loan on that element of the
// operand only, and relocating through a binding relocates that element.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Box { int v; ~Box(); };

void f(int);

void borrow_element((int, int) t, int z) {
  int^ r = match(mut t) -> int^ {
    [x, _] => ^x; // expected-note {{mutable borrow of 't.0' created here}}
  };
  f(t.1);
  f(t.0); // expected-error {{cannot read 't.0' while it is mutably borrowed}}
  *r = z; // expected-note {{borrow later used here, through 'r'}}
}

void relocate_element((Box, Box) t) {
  Box b = match(t) -> Box { [x, _] => rel x; }; // expected-note {{'t.0' relocated here}}
  f(t.1.v);
  f(t.0.v); // expected-error {{cannot use 't.0.v' of type 'int' after it was relocated}}
}
