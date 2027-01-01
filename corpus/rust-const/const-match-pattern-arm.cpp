// A match on an optional in a constant, with an arm that binds the value
// and a wildcard arm.
//
// Translated from rust-lang/rust tests/ui/consts/const-match-pattern-arm.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr bool direct = match(std2::optional<bool>(.some(true))) -> bool {
  .some(value) => true;
  _ => false;
};
constexpr bool in_function() safe {
  return match(std2::optional<bool>(.some(true))) -> bool {
    .some(value) => true;
    _ => false;
  };
}
static_assert(direct && in_function());
