// Mutating through a shared borrow, of a vector or of an integer, is
// rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-85765.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrow, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<std2::vector<int>> test {};
  const std2::vector<std2::vector<int>>^ rofl = ^test;
  mut rofl->push_back(std2::vector<int>()); // expected-error {{cannot initialize a parameter of type 'std2::vector<std2::vector<int>> ^' with an rvalue of type 'const std2::vector<std2::vector<int>> ^'}}

  int mutvar = 42;
  const int^ r = ^const mutvar;
  *r = 0; // expected-error {{read-only variable is not assignable}}

  const size_t^ x = ^size_t{0};
  *x = 1; // expected-error {{read-only variable is not assignable}}

  const size_t^ y = ^(size_t)0;
  *y = 1; // expected-error {{read-only variable is not assignable}}
}

// expected-note@*:* {{passing argument to parameter 'self' here}}
