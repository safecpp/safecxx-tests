// Reading a field of a value after it was moved is rejected.
//
// Rust's 0..1, a Range<i32>, which is not Copy, becomes a struct moved with
// rel.
//
// Translated from rust-lang/rust tests/ui/nll/issue-51512.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Range { int start; int end; };

int main() safe {
  Range range { 0, 1 };
  Range r = rel range; // expected-note {{'range' relocated here}}
  int x = range.start; // expected-error {{cannot use 'range.start' of type 'int' after it was relocated}}
}
