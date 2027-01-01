// An assertion in a constant: one that fails is an error. Rust's assert! is
// a panic when its condition is false.
//
// Translated from rust-lang/rust tests/ui/consts/control-flow/assert.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

constexpr bool holds(bool condition) safe {
  if (!condition) std2::panic("assertion failed");
  return true;
}
constexpr bool first = holds(true);
constexpr bool second = holds(false); // expected-error {{must be initialized by a constant expression}}
static_assert(true);
static_assert(false); // expected-error {{static assertion failed}}
