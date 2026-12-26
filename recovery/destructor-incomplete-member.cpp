// The checker skips the constructors and destructor of a class with a member
// of incomplete type, which it can't destroy, and still checks the functions
// after it.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct outer {
  struct inner; // expected-note {{forward declaration of 'outer::inner'}}
  inner i; // expected-error {{field has incomplete type 'inner'}}
  outer() safe {}
  ~outer() safe {}
};

int after() safe {
  int x = 1;
  int^ r = ^x;
  x = 2; // expected-error {{cannot write to 'x' while it is mutably borrowed}}
  // expected-note@-2 {{borrow}}
  return *r; // expected-note {{later}}
}
