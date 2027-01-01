// The try operator in a constexpr function: 'return?' on an optional with a
// value carries on, and on none returns none.
//
// Translated from rust-lang/rust tests/ui/consts/control-flow/try.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr std2::optional<int> opt() safe {
  std2::optional<int> x = .some(2);
  int value = return? rel x;
  return .none;
}
constexpr std2::optional<int> stops(std2::optional<int> x) safe {
  int value = return? rel x;
  return .some(value + 1);
}
static_assert(opt().is_none());
static_assert(stops(.some(2)).unwrap_or(0) == 3);
static_assert(stops(.none).is_none());
