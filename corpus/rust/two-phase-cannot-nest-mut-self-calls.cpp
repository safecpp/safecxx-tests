// A nested call that mutably borrows a vector, inside the argument of a call
// that has already taken a shared borrow of it, is rejected.
//
// Rust's block argument "{ vec.push(2); 0 }" becomes a call to a function
// that pushes through a mutable borrow and returns 0. Vec::get becomes the
// const operator[].
//
// Translated from rust-lang/rust tests/ui/borrowck/two-phase-cannot-nest-mut-self-calls.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

size_t push_then_zero(std2::vector<int>^ vec) safe {
  mut vec.push_back(2);
  return 0;
}

int main() safe {
  std2::vector<int> vec { 0, 1 };
  int _ = vec[push_then_zero(^vec)]; // expected-error {{cannot mutably borrow 'vec' while it is borrowed}} \
                                     // expected-note {{shared borrow of 'vec' created here}} \
                                     // expected-note {{borrow later used here}}
}
