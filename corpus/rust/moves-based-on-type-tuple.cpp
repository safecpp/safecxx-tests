// Moving the same parameter into both elements of a tuple is rejected.
//
// Translated from rust-lang/rust tests/ui/moves/moves-based-on-type-tuple.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

std2::box<(std2::box<long>, std2::box<long>)> dup(std2::box<long> x) safe {
  return std2::box<(std2::box<long>, std2::box<long>)>((rel x, rel x)); // expected-error {{cannot use 'x' of type 'std2::box<long>' after it was relocated}}
                                                                        // expected-note@-1 {{'x' relocated here}}
}

int main() safe {
  dup(std2::box<long>(3));
}
