// '||' whose second operand is a constant (issue 30891).
//
// Translated from rust-lang/rust tests/ui/consts/short-circuit-or-with-const-bool.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

constexpr bool ERROR_CONST = true;
constexpr bool get() safe { return false || ERROR_CONST; }
static_assert(get());
