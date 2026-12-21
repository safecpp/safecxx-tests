// Using a tuple after one of its elements was moved out is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/move-subpaths-moves-root.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  (std2::vector<int>,) x = (std2::vector<int>{1, 2, 3},);
  drp x.0; // expected-note {{'x.0' dropped here}}
  drp x;   // expected-error {{cannot use 'x' of type '(std2::vector<int>, )' after it was dropped}}
}
