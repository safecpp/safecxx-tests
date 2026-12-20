// Writing through a shared borrow is rejected.
//
// Rust's let ref my_ref @ _ = 0 borrows a temporary whose lifetime the let
// extends; here the borrowed value is a local.
//
// Translated from rust-lang/rust tests/ui/nll/issue-51244.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrow
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int main() safe {
  int value = 0;
  const int^ my_ref = ^const value;
  *my_ref = 0; // expected-error {{read-only variable is not assignable}}
}
