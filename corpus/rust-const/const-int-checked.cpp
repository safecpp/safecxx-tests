// Arithmetic that reports overflow as an optional, in constants: the cases
// of Rust's overflowing_add test with std2's checked forms, which give the
// value or none. const-int-overflowing.cpp has them with the overflowing
// forms.
//
// Translated from rust-lang/rust tests/ui/consts/const-int-overflowing-rpass.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr unsigned U32_MAX = 4294967295u;
static_assert(std2::checked_add(5u, 2u).unwrap_or(0) == 7);
static_assert(std2::checked_add(U32_MAX, 1u).is_none());
static_assert(std2::checked_sub(5u, 2u).unwrap_or(0) == 3);
static_assert(std2::checked_sub(0u, 1u).is_none());
static_assert(std2::checked_mul(5u, 2u).unwrap_or(0) == 10);
static_assert(std2::checked_mul(1000000000u, 10u).is_none());
static_assert(std2::checked_neg(0).unwrap_or(1) == 0);
static_assert(std2::checked_abs(10).unwrap_or(0) == 10);
static_assert(std2::checked_abs(-10).unwrap_or(0) == 10);
static_assert(std2::checked_abs(-2147483647 - 1).is_none());
static_assert(std2::checked_neg(-2147483647 - 1).is_none());
