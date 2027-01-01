// Arithmetic that gives the wrapped value and whether it overflowed, in
// constants. The shifts of the Rust test are left out: std2 has no
// overflowing shift.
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
constexpr int I32_MIN = -2147483647 - 1;

constexpr (unsigned, bool) ADD_A = std2::overflowing_add(5u, 2u);
constexpr (unsigned, bool) ADD_B = std2::overflowing_add(U32_MAX, 1u);
constexpr (unsigned, bool) SUB_A = std2::overflowing_sub(5u, 2u);
constexpr (unsigned, bool) SUB_B = std2::overflowing_sub(0u, 1u);
constexpr (unsigned, bool) MUL_A = std2::overflowing_mul(5u, 2u);
constexpr (unsigned, bool) MUL_B = std2::overflowing_mul(1000000000u, 10u);
constexpr (unsigned, bool) NEG_A = std2::overflowing_neg(0u);
constexpr (unsigned, bool) NEG_B = std2::overflowing_neg(U32_MAX);
constexpr (int, bool) ABS_POS = std2::overflowing_abs(10);
constexpr (int, bool) ABS_NEG = std2::overflowing_abs(-10);
constexpr (int, bool) ABS_MIN = std2::overflowing_abs(I32_MIN);

static_assert(ADD_A == (7u, false));
static_assert(ADD_B == (0u, true));
static_assert(SUB_A == (3u, false));
static_assert(SUB_B == (U32_MAX, true));
static_assert(MUL_A == (10u, false));
static_assert(MUL_B == (1410065408u, true));
static_assert(NEG_A == (0u, false));
static_assert(NEG_B == (1u, true));
static_assert(ABS_POS == (10, false));
static_assert(ABS_NEG == (10, false));
static_assert(ABS_MIN == (I32_MIN, true));
