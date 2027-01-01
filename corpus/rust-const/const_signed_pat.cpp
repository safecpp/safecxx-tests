// A range pattern whose lower bound is a negative constant. A name in a
// pattern is a binding here, so the constant is written in parentheses.
//
// Translated from rust-lang/rust tests/ui/consts/const-eval/const_signed_pat.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
constexpr signed char MIN = -5;
constexpr int where(signed char v) safe {
  return match(v) -> int { (MIN)..=-1 => 1; _ => 0; };
}
static_assert(where(5) == 0);
static_assert(where(-5) == 1);
static_assert(where(-1) == 1);
static_assert(where(-6) == 0);
static_assert(where(0) == 0);
