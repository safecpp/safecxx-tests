// Saturating addition and subtraction in constants, at 32 and 128 bits.
//
// Translated from rust-lang/rust tests/ui/consts/const-int-saturating-arith.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr unsigned U32_MAX = 4294967295u;
constexpr int I32_MAX = 2147483647;
constexpr int I32_MIN = -2147483647 - 1;
constexpr unsigned __int128 U128_MAX = ~(unsigned __int128)0;
constexpr __int128 I128_MAX = (__int128)(U128_MAX >> 1);
constexpr __int128 I128_MIN = -I128_MAX - 1;

static_assert(std2::saturating_add(42u, 2u) == 44);
static_assert(std2::saturating_add(U32_MAX, 1u) == U32_MAX);
static_assert(std2::saturating_add(U128_MAX, (unsigned __int128)1) == U128_MAX);
static_assert(std2::saturating_add(I128_MAX, (__int128)1) == I128_MAX);
static_assert(std2::saturating_add(I128_MIN, (__int128)-1) == I128_MIN);
static_assert(std2::saturating_sub(42u, 2u) == 40);
static_assert(std2::saturating_sub(1u, 2u) == 0);
static_assert(std2::saturating_sub(-42, 2) == -44);
static_assert(std2::saturating_sub(I32_MIN, 1) == I32_MIN);
static_assert(std2::saturating_sub(I32_MAX, -1) == I32_MAX);
static_assert(std2::saturating_sub((unsigned __int128)0, (unsigned __int128)1) == 0);
static_assert(std2::saturating_sub(I128_MIN, (__int128)1) == I128_MIN);
static_assert(std2::saturating_sub(I128_MAX, (__int128)-1) == I128_MAX);
