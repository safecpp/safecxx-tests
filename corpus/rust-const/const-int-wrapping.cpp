// Arithmetic that wraps, in constants. std2 has wrapping_add, wrapping_sub,
// wrapping_mul and wrapping_neg; Rust's wrapping shifts and wrapping_abs
// have no counterpart there and are left out.
//
// Translated from rust-lang/rust tests/ui/consts/const-int-wrapping-rpass.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr unsigned U32_MAX = 4294967295u;
static_assert(std2::wrapping_add(200u, 55u) == 255);
static_assert(std2::wrapping_add(200u, U32_MAX) == 199);
static_assert(std2::wrapping_sub(100u, 100u) == 0);
static_assert(std2::wrapping_sub(100u, U32_MAX) == 101);
static_assert(std2::wrapping_mul(static_cast<unsigned char>(10), static_cast<unsigned char>(12)) == 120);
static_assert(std2::wrapping_mul(static_cast<unsigned char>(25), static_cast<unsigned char>(12)) == 44);
static_assert(std2::wrapping_neg(5u) == 4294967291u);
static_assert(std2::wrapping_neg(1234567890u) == 3060399406u);
// The signed ones wrap too, where plain arithmetic is an error.
static_assert(std2::wrapping_add(2147483647, 1) == -2147483647 - 1);
static_assert(std2::wrapping_neg(-2147483647 - 1) == -2147483647 - 1);
