// Moving a box out while a borrow of its contents is live is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-unary-move.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void free(std2::box<int> _x) safe { }

int foo(std2::box<int> x) safe {
  const int^ y = ^const *x; // expected-note {{shared borrow of '*x' created here}}
  free(rel x);              // expected-error {{cannot relocate 'x' while it is borrowed}}
  return *y;                // expected-note {{borrow later used here, through 'y'}}
}

int main() safe { }
