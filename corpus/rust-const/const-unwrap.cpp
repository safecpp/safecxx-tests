// Taking the value of an optional in a constant: an error when it is none.
// Rust's unwrap is or_panic.
//
// Translated from rust-lang/rust tests/ui/consts/const-unwrap.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

constexpr int FOO = std2::optional<int>(.some(42)).or_panic();
static_assert(FOO == 42);
constexpr int BAR = std2::optional<int>(.none).or_panic(); // expected-error {{must be initialized by a constant expression}}
constexpr int BAZ = std2::optional<int>(.none).expect("absolutely not!"); // expected-error {{must be initialized by a constant expression}}
