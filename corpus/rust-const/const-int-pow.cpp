// Powers in constants: the plain, checked, wrapping, overflowing and
// saturating forms, and the powers of two. Rust's is_power_of_two is
// has_single_bit and its checked_next_power_of_two is bit_ceil; the plain
// next_power_of_two is bit_ceil with or_panic, and the wrapping one with a
// default of 0. A power that doesn't fit is an error in a constant.
//
// Translated from rust-lang/rust tests/ui/consts/const-int-pow-rpass.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

constexpr unsigned U32_MAX = 4294967295u;

static_assert(!std2::has_single_bit(0u));
static_assert(std2::has_single_bit(32u));
static_assert(!std2::has_single_bit(33u));

constexpr unsigned char POW = std2::pow((unsigned char)3, 5);
constexpr std2::optional<unsigned char> CHECKED_POW_OK = std2::checked_pow((unsigned char)3, 5);
constexpr std2::optional<unsigned char> CHECKED_POW_OVERFLOW = std2::checked_pow((unsigned char)3, 6);
constexpr unsigned char WRAPPING_POW = std2::wrapping_pow((unsigned char)3, 6);
constexpr (unsigned char, bool) OVERFLOWING_POW = std2::overflowing_pow((unsigned char)3, 6);
constexpr unsigned char SATURATING_POW = std2::saturating_pow((unsigned char)3, 6);

static_assert(POW == 243);
static_assert(CHECKED_POW_OK.unwrap_or(0) == 243);
static_assert(CHECKED_POW_OVERFLOW.is_none());
static_assert(WRAPPING_POW == 217);
static_assert(OVERFLOWING_POW == ((unsigned char)217, true));
static_assert(SATURATING_POW == 255);

static_assert(std2::bit_ceil(3u).or_panic() == 4);
static_assert(std2::bit_ceil(3u).unwrap_or(0) == 4);
static_assert(std2::bit_ceil(U32_MAX).is_none());
static_assert(std2::bit_ceil(U32_MAX).unwrap_or(0) == 0);

constexpr unsigned char TOO_BIG = std2::pow((unsigned char)3, 6); // expected-error {{must be initialized by a constant expression}}
