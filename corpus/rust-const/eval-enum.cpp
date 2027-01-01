// Division by zero in the value of an enumerator is an error.
//
// Translated from rust-lang/rust tests/ui/consts/eval-enum.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
enum class Test {
  DivZero = 1 / 0, // expected-error {{is not a constant expression}}
  RemZero = 1 % 0, // expected-error {{is not a constant expression}}
};
