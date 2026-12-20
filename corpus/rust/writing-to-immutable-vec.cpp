// Writing an element of an immutable vector is rejected.
//
// Rust's immutable binding becomes a const vector, so 'mut v[1]' picks the
// const operator[].
//
// Translated from rust-lang/rust tests/ui/borrowck/writing-to-immutable-vec.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  const std2::vector<long> v { 1, 2, 3 };
  mut v[1] = 4; // expected-error {{read-only variable is not assignable}}
}
