// A constant whose fields are read in a constant. Rust's tuple struct is a
// tuple here.
//
// Translated from rust-lang/rust tests/ui/consts/const-tuple-struct.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
using Bar = (int, int);
constexpr Bar X = (1, 2);

constexpr bool check() safe {
  return match(X) -> bool { [x, y] => x == 1 && y == 2; };
}
static_assert(check());
static_assert(X.0 == 1 && X.1 == 2);
