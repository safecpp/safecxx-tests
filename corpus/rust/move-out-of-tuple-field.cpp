// Moving a field of a tuple or a struct twice is rejected.
//
// Rust's shadowing second x becomes x2, and the tuple struct's field 0
// becomes a member named _0.
//
// Translated from rust-lang/rust tests/ui/moves/move-out-of-tuple-field.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Foo { std2::box<long> _0; };

int main() safe {
  (std2::box<long>,) x = (std2::box<long>(1),);
  std2::box<long> y = rel x.0; // expected-note {{'x.0' relocated here}}
  std2::box<long> z = rel x.0; // expected-error {{cannot use 'x.0' of type 'std2::box<long>' after it was relocated}}

  Foo x2 { std2::box<long>(1) };
  std2::box<long> y2 = rel x2._0; // expected-note {{'x2._0' relocated here}}
  std2::box<long> z2 = rel x2._0; // expected-error {{cannot use 'x2._0' of type 'std2::box<long>' after it was relocated}}
}
