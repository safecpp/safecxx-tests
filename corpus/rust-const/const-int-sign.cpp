// The sign of an integer in constants. Rust's is_negative and is_positive
// are comparisons with zero.
//
// Translated from rust-lang/rust tests/ui/consts/const-int-sign-rpass.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr int SIGNUM_POS = std2::signum(10);
constexpr int SIGNUM_NIL = std2::signum(0);
constexpr int SIGNUM_NEG = std2::signum(-42);
constexpr int ABS_A = std2::abs(10);
constexpr int ABS_B = std2::abs(-10);

static_assert(-10 < 0 && !(10 < 0));
static_assert(!(-10 > 0) && 10 > 0);
static_assert(SIGNUM_POS == 1);
static_assert(SIGNUM_NIL == 0);
static_assert(SIGNUM_NEG == -1);
static_assert(ABS_A == 10);
static_assert(ABS_B == 10);
