// Parsing an integer in a constant expression. std2::parse reads decimal
// only, so Rust's two cases of a radix out of range have no counterpart; a
// radix of 16 through from_str_radix is std2::parse<T>(s, 16).
//
// Translated from rust-lang/rust tests/ui/consts/const-eval/parse_ints.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr bool ok() safe {
  return match(std2::parse<int>("-1234")) -> bool {
    .ok(x) => x == -1234;
    .err(e) => false;
  };
}
static_assert(ok());
static_assert(std2::parse<int>("12x").is_err());
