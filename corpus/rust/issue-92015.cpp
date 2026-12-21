// Writing through a shared borrow returned by unwrap is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-92015.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrow, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  const int^ foo = std2::optional<const int^>(.some(^const 0)).or_panic();
  *foo = 1; // expected-error {{read-only variable is not assignable}}
}
