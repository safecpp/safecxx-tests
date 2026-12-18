// Translated from rust-lang/rust library/coretests/tests/num/uint_macros.rs,
// midpoint.rs and nonzero.rs at commit 7814736. The originals are licensed
// under MIT or Apache-2.0; this translation is under the same terms.
//
// Only the tests of what std2's numeric functions provide are here: 4 of
// uint_macros.rs's 46 (test_overflows, test_count_ones, test_rotate,
// test_swap_bytes, each for u8, u16, u32 and u64 as the macro instantiates
// them), 1 of midpoint.rs's 5, and the unsigned lines of nonzero.rs's
// nonzero_leading_zeros and nonzero_trailing_zeros. Not translated:
//   - int_macros.rs (41 tests): its bit tests are on signed types, and
//     std2's popcount, rotl, rotr, byteswap, countl_zero and countr_zero
//     take unsigned types only, as <bit> does. Nothing else in it has a
//     std2 counterpart (abs, signum, pow, div_floor, from_str, carrying
//     arithmetic, unbounded shifts).
//   - the rest of uint_macros.rs (41): count_zeros, bit_width, funnel
//     shifts, carryless_mul, extract and deposit bits, reverse_bits, to_le
//     and to_be, checked_div, isolate and highest/lowest one, from_str, pow,
//     isqrt, div_floor and div_ceil, next_multiple_of, carrying arithmetic,
//     unbounded shifts, div_exact.
//   - test_midpoint in both files, and midpoint_obvious_impl_i8,
//     midpoint_obvious_impl_u8, midpoint_order_expectation_i8 and
//     midpoint_order_expectation_u8: Rust's midpoint rounds toward zero for
//     signed types and down for unsigned, and is the same whichever way
//     round its arguments are. std2::midpoint rounds toward its first
//     argument, as std::midpoint does, so midpoint(4, 3) is 4 where Rust's
//     is 3.
// The Rust files contain no tests of checked_add and its relatives as
// functions; those are covered by test/std2/unit/numeric.pass.cpp.
// rotate_left and rotate_right are rotl and rotr, swap_bytes is byteswap,
// count_ones is popcount, leading_zeros and trailing_zeros are countl_zero
// and countr_zero.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"
#include <cstdint>

#feature on safety

template<class T>
void uint_module() safe {
  const T MIN = 0;
  const T MAX = static_cast<T>(~T(0));

  // test_overflows
  CHECK(MAX > 0);
  CHECK(MIN <= 0);
  CHECK(std2::wrapping_add(static_cast<T>(MIN + MAX), T(1)) == 0);

  const T A = 0b0101100;
  const T B = 0b0100001;
  const T C = 0b1111001;
  const T _0 = 0;
  const T _1 = static_cast<T>(~T(0));

  // test_count_ones
  CHECK(std2::popcount(A) == 3);
  CHECK(std2::popcount(B) == 2);
  CHECK(std2::popcount(C) == 5);

  // test_rotate
  CHECK_EQ(std2::rotr(std2::rotr(std2::rotl(A, 6), 2), 4), A);
  CHECK_EQ(std2::rotr(std2::rotl(std2::rotl(B, 3), 2), 5), B);
  CHECK_EQ(std2::rotr(std2::rotr(std2::rotl(C, 6), 2), 4), C);

  // Rotating these should make no difference. 124 bits, to check that
  // overlong rotations are defined.
  CHECK_EQ(std2::rotl(_0, 124), _0);
  CHECK_EQ(std2::rotl(_1, 124), _1);
  CHECK_EQ(std2::rotr(_0, 124), _0);
  CHECK_EQ(std2::rotr(_1, 124), _1);

  // Rotating by 0 should have no effect
  CHECK_EQ(std2::rotl(A, 0), A);
  CHECK_EQ(std2::rotl(B, 0), B);
  CHECK_EQ(std2::rotl(C, 0), C);
  // Rotating by a multiple of word size should also have no effect
  CHECK_EQ(std2::rotl(A, 128), A);
  CHECK_EQ(std2::rotl(B, 128), B);
  CHECK_EQ(std2::rotl(C, 128), C);

  // test_swap_bytes
  CHECK_EQ(std2::byteswap(std2::byteswap(A)), A);
  CHECK_EQ(std2::byteswap(std2::byteswap(B)), B);
  CHECK_EQ(std2::byteswap(std2::byteswap(C)), C);

  // Swapping these should make no difference
  CHECK_EQ(std2::byteswap(_0), _0);
  CHECK_EQ(std2::byteswap(_1), _1);
}

// midpoint(-a, -b) == -midpoint(a, b)
void midpoint_negative_expectation() safe {
  for (int a = 0; a <= 127; ++a) {
    for (int b = 0; b <= 127; ++b) {
      CHECK_EQ(std2::midpoint((std::int8_t)-a, (std::int8_t)-b),
               (std::int8_t)-std2::midpoint((std::int8_t)a, (std::int8_t)b));
    }
  }
}

void nonzero_leading_zeros() safe {
  CHECK_EQ(std2::countl_zero(std::uint8_t(1)), 7);
  CHECK_EQ(std2::countl_zero(std::uint16_t(1)), 15);
  CHECK_EQ(std2::countl_zero(std::uint32_t(1)), 31);
  CHECK_EQ(std2::countl_zero(std::uint64_t(1)), 63);
  CHECK_EQ(std2::countl_zero(std::size_t(1)), (int)(sizeof(std::size_t) * 8) - 1);

  CHECK_EQ(std2::countl_zero(std::uint8_t(0xff >> 2)), 2);
  CHECK_EQ(std2::countl_zero(std::uint16_t(0xffff >> 2)), 2);
  CHECK_EQ(std2::countl_zero(std::uint32_t(0xffffffffu >> 2)), 2);
  CHECK_EQ(std2::countl_zero(std::uint64_t(~std::uint64_t(0) >> 2)), 2);
  CHECK_EQ(std2::countl_zero(std::size_t(~std::size_t(0) >> 2)), 2);

  CHECK_EQ(std2::countl_zero(std::uint8_t(0xff)), 0);
  CHECK_EQ(std2::countl_zero(std::uint16_t(0xffff)), 0);
  CHECK_EQ(std2::countl_zero(std::uint32_t(0xffffffffu)), 0);
  CHECK_EQ(std2::countl_zero(~std::uint64_t(0)), 0);
  CHECK_EQ(std2::countl_zero(~std::size_t(0)), 0);
}

void nonzero_trailing_zeros() safe {
  CHECK_EQ(std2::countr_zero(std::uint8_t(1)), 0);
  CHECK_EQ(std2::countr_zero(std::uint16_t(1)), 0);
  CHECK_EQ(std2::countr_zero(std::uint32_t(1)), 0);
  CHECK_EQ(std2::countr_zero(std::uint64_t(1)), 0);
  CHECK_EQ(std2::countr_zero(std::size_t(1)), 0);

  CHECK_EQ(std2::countr_zero(std::uint8_t(1 << 2)), 2);
  CHECK_EQ(std2::countr_zero(std::uint16_t(1 << 2)), 2);
  CHECK_EQ(std2::countr_zero(std::uint32_t(1 << 2)), 2);
  CHECK_EQ(std2::countr_zero(std::uint64_t(1 << 2)), 2);
  CHECK_EQ(std2::countr_zero(std::size_t(1 << 2)), 2);

  CHECK_EQ(std2::countr_zero(std::uint8_t(1 << 7)), 7);
  CHECK_EQ(std2::countr_zero(std::uint16_t(1 << 15)), 15);
  CHECK_EQ(std2::countr_zero(std::uint32_t(1u << 31)), 31);
  CHECK_EQ(std2::countr_zero(std::uint64_t(1) << 63), 63);
}

int main() safe {
  uint_module<std::uint8_t>();
  uint_module<std::uint16_t>();
  uint_module<std::uint32_t>();
  uint_module<std::uint64_t>();
  midpoint_negative_expectation();
  nonzero_leading_zeros();
  nonzero_trailing_zeros();
  return 0;
}
