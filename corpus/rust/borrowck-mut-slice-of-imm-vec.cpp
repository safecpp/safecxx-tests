// A mutable slice of an immutable (const) vector can't be taken.
//
// Rust's "&mut v" coerces the Vec to a slice; std2 spells that slice().
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-mut-slice-of-imm-vec.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-mut, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void write([int; dyn]^ v) safe { // expected-note {{candidate function not viable: no known conversion from 'const [value_type; dyn] ^' to '[int; dyn] ^'}}
  v[0] += 1;
}

int main() safe {
  const std2::vector<int> v { 1, 2, 3 };
  write(mut v.slice()); // expected-error {{no matching function for call to 'write'}}
}
