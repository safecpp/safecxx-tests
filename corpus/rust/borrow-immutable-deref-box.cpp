// A mutable borrow of the contents of an immutable (const) box is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrow-immutable-deref-box.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrow, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void f(unsigned^ x) safe { } // expected-note {{candidate function not viable: no known conversion from 'const unsigned int ^' to 'unsigned int ^'}}

int main() safe {
  const std2::box<unsigned> x(3);
  f(^*x); // expected-error {{no matching function for call to 'f'}}
}
