// '&&' in constants, directly and through a local.
//
// Translated from rust-lang/rust tests/ui/consts/const_short_circuit.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

constexpr bool a = false && false;
constexpr bool b = true && false;
constexpr bool c() safe {
  bool x = true && false;
  return x;
}
static_assert(!a && !b && !c());
