// A match over every alternative of a choice with no payloads, and one with
// only a wildcard, in constexpr functions.
//
// Translated from rust-lang/rust tests/ui/consts/control-flow/exhaustive-c-like-enum-match.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

choice E { A, B, C };

constexpr void f(E e) safe {
  match(e) -> void {
    .A => { }
    .B => { }
    .C => { }
  };
}

constexpr std::size_t g(E e) safe {
  return match(e) -> std::size_t { _ => 0; };
}

constexpr std::size_t X = g(.C);
static_assert(X == 0);
static_assert(g(.A) == 0);
constexpr bool all() safe { f(.A); f(.B); f(.C); return true; }
static_assert(all());
