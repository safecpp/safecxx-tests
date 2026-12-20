// Writing through an immutable by-value box parameter, of a function or of a
// closure, is rejected.
//
// Rust's immutable bindings become const parameters.
//
// Translated from rust-lang/rust tests/ui/borrowck/immut-function-arguments.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void f(const std2::box<long> y) safe {
  *mut y = 5; // expected-error {{read-only variable is not assignable}}
}

void g() safe {
  auto _frob = [](const std2::box<long> q) safe { *mut q = 2; }; // expected-error {{read-only variable is not assignable}}
}

int main() safe { }
