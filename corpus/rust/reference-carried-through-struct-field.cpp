// A mutable borrow stored in a struct field keeps the borrowed variable
// exclusively borrowed while the struct is used.
//
// Translated from rust-lang/rust tests/ui/nll/reference-carried-through-struct-field.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Wrap/(a) { int^/a w; };

void foo() {
  int x = 22;
  Wrap wrapper { ^x }; // expected-note {{mutable borrow of 'x' created here}}
  x += 1;              // expected-error {{cannot read 'x' while it is mutably borrowed}}
  *wrapper.w += 1;     // expected-note {{borrow later used here, through 'wrapper'}}
}
