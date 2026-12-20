// Using a box after it was dropped is rejected; the earlier move, followed
// by a reassignment, is not reported.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-reinit.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::box<int> x(0);
  std2::box<int> _u = rel x; // not reported: x is assigned again below
  x = std2::box<int>(1);
  drp x;                     // expected-note {{'x' dropped here}}
  auto _ = (1, rel x);       // expected-error {{cannot use 'x' of type 'std2::box<int>' after it was dropped}}
}
