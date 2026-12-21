// Translated from rust-lang/rust library/std/tests/num.rs and
// library/coretests/tests/num/wrapping.rs at commit 7814736. The originals
// are licensed under MIT or Apache-2.0; this translation is under the same
// terms.
//
// From std/tests/num.rs, 7 of its 25 tests: test_saturating_add_uint,
// test_saturating_sub_uint, test_saturating_add_int,
// test_saturating_sub_int, test_checked_add, test_checked_sub and
// test_checked_mul. Not translated:
//   - std2 has no such function (16): is_power_of_two, next_power_of_two
//     and checked_next_power_of_two, each for five types, and pow.
//   - test_uint_to_str_overflow and test_uint_from_str_overflow (2): they
//     test the conversion between integers and text, which
//     test/std2/unit/string-convert.pass.cpp covers.
// From wrapping.rs, the wrapping_add, wrapping_sub and wrapping_mul lines
// of wrapping_int_api, 1 of its 14 tests. Not translated:
//   - the wrapping_div, wrapping_rem and wrapping_neg lines of that test:
//     std2 has no such function.
//   - test_wrapping_i8 and its 11 relatives, and wrapping_const (13): the
//     Wrapping<T> type, whose operators wrap, has no std2 counterpart.
// usize is std::size_t and isize is std::ptrdiff_t; the lines for a 32-bit
// isize and usize are left out.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"
#include <cstddef>
#include <cstdint>

#feature on safety

using usize = std::size_t;
using isize = std::ptrdiff_t;
using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

const usize USIZE_MAX = ~usize(0);
const isize ISIZE_MAX = (isize)(USIZE_MAX >> 1);
const isize ISIZE_MIN = -ISIZE_MAX - 1;

template<class T>
bool is_some(std2::optional<T> o, T want) safe {
  return o.is_some() && o.or_panic() == want;
}

void test_saturating_add_uint() safe {
  CHECK_EQ(std2::saturating_add(usize(3), usize(5)), usize(8));
  CHECK_EQ(std2::saturating_add(usize(3), USIZE_MAX - 1), USIZE_MAX);
  CHECK_EQ(std2::saturating_add(USIZE_MAX, USIZE_MAX), USIZE_MAX);
  CHECK_EQ(std2::saturating_add(USIZE_MAX - 2, usize(1)), USIZE_MAX - 1);
}

void test_saturating_sub_uint() safe {
  CHECK_EQ(std2::saturating_sub(usize(5), usize(3)), usize(2));
  CHECK_EQ(std2::saturating_sub(usize(3), usize(5)), usize(0));
  CHECK_EQ(std2::saturating_sub(usize(0), usize(1)), usize(0));
  CHECK_EQ(std2::saturating_sub(USIZE_MAX - 1, USIZE_MAX), usize(0));
}

void test_saturating_add_int() safe {
  CHECK_EQ(std2::saturating_add(i32(3), i32(5)), 8);
  CHECK_EQ(std2::saturating_add(isize(3), ISIZE_MAX - 1), ISIZE_MAX);
  CHECK_EQ(std2::saturating_add(ISIZE_MAX, ISIZE_MAX), ISIZE_MAX);
  CHECK_EQ(std2::saturating_add(ISIZE_MAX - 2, isize(1)), ISIZE_MAX - 1);
  CHECK_EQ(std2::saturating_add(i32(3), i32(-5)), -2);
  CHECK_EQ(std2::saturating_add(ISIZE_MIN, isize(-1)), ISIZE_MIN);
  CHECK_EQ(std2::saturating_add(isize(-2), -ISIZE_MAX), ISIZE_MIN);
}

void test_saturating_sub_int() safe {
  CHECK_EQ(std2::saturating_sub(i32(3), i32(5)), -2);
  CHECK_EQ(std2::saturating_sub(ISIZE_MIN, isize(1)), ISIZE_MIN);
  CHECK_EQ(std2::saturating_sub(isize(-2), ISIZE_MAX), ISIZE_MIN);
  CHECK_EQ(std2::saturating_sub(i32(3), i32(-5)), 8);
  CHECK_EQ(std2::saturating_sub(isize(3), -(ISIZE_MAX - 1)), ISIZE_MAX);
  CHECK_EQ(std2::saturating_sub(ISIZE_MAX, -ISIZE_MAX), ISIZE_MAX);
  CHECK_EQ(std2::saturating_sub(ISIZE_MAX - 2, isize(-1)), ISIZE_MAX - 1);
}

void test_checked_add() safe {
  usize five_less = USIZE_MAX - 5;
  CHECK(is_some(std2::checked_add(five_less, usize(0)), USIZE_MAX - 5));
  CHECK(is_some(std2::checked_add(five_less, usize(1)), USIZE_MAX - 4));
  CHECK(is_some(std2::checked_add(five_less, usize(2)), USIZE_MAX - 3));
  CHECK(is_some(std2::checked_add(five_less, usize(3)), USIZE_MAX - 2));
  CHECK(is_some(std2::checked_add(five_less, usize(4)), USIZE_MAX - 1));
  CHECK(is_some(std2::checked_add(five_less, usize(5)), USIZE_MAX));
  CHECK(std2::checked_add(five_less, usize(6)).is_none());
  CHECK(std2::checked_add(five_less, usize(7)).is_none());
}

void test_checked_sub() safe {
  CHECK(is_some(std2::checked_sub(usize(5), usize(0)), usize(5)));
  CHECK(is_some(std2::checked_sub(usize(5), usize(1)), usize(4)));
  CHECK(is_some(std2::checked_sub(usize(5), usize(2)), usize(3)));
  CHECK(is_some(std2::checked_sub(usize(5), usize(3)), usize(2)));
  CHECK(is_some(std2::checked_sub(usize(5), usize(4)), usize(1)));
  CHECK(is_some(std2::checked_sub(usize(5), usize(5)), usize(0)));
  CHECK(std2::checked_sub(usize(5), usize(6)).is_none());
  CHECK(std2::checked_sub(usize(5), usize(7)).is_none());
}

void test_checked_mul() safe {
  usize third = USIZE_MAX / 3;
  CHECK(is_some(std2::checked_mul(third, usize(0)), usize(0)));
  CHECK(is_some(std2::checked_mul(third, usize(1)), third));
  CHECK(is_some(std2::checked_mul(third, usize(2)), third * 2));
  CHECK(is_some(std2::checked_mul(third, usize(3)), third * 3));
  CHECK(std2::checked_mul(third, usize(4)).is_none());
}

template<class T>
T max_of() safe {
  using U = std::make_unsigned_t<T>;
  U all = (U)~U(0);
  return std::is_signed_v<T> ? (T)(all >> 1) : (T)all;
}

template<class T>
T min_of() safe {
  return std::is_signed_v<T> ? (T)(-max_of<T>() - 1) : T(0);
}

template<class T>
void wraps_at_the_ends() safe {
  CHECK_EQ(std2::wrapping_add(max_of<T>(), T(1)), min_of<T>());
  CHECK_EQ(std2::wrapping_sub(min_of<T>(), T(1)), max_of<T>());
}

// assert_eq!(e.wrapping_mul(f), e * f): the product fits.
template<class T>
void check_mul_no_wrap(T e, T f) safe {
  CHECK_EQ(std2::wrapping_mul(e, f), (T)(e * f));
}

// assert_eq!(e.wrapping_mul(f), e)
template<class T>
void check_mul_wraps(T e, T f) safe {
  CHECK_EQ(std2::wrapping_mul(e, f), e);
}

void wrapping_int_api() safe {
  wraps_at_the_ends<i8>();
  wraps_at_the_ends<i16>();
  wraps_at_the_ends<i32>();
  wraps_at_the_ends<i64>();
  wraps_at_the_ends<isize>();

  wraps_at_the_ends<u8>();
  wraps_at_the_ends<u16>();
  wraps_at_the_ends<u32>();
  wraps_at_the_ends<u64>();
  wraps_at_the_ends<usize>();

  CHECK_EQ(std2::wrapping_mul((i8)(u8)0xfe, i8(16)), (i8)(u8)0xe0);
  CHECK_EQ(std2::wrapping_mul((i16)(u16)0xfedc, i16(16)), (i16)(u16)0xedc0);
  CHECK_EQ(std2::wrapping_mul((i32)0xfedcba98u, i32(16)), (i32)0xedcba980u);
  CHECK_EQ(std2::wrapping_mul((i64)0xfedcba9876543217ull, i64(16)), (i64)0xedcba98765432170ull);
  CHECK_EQ(std2::wrapping_mul((isize)0xfedcba9876543217ull, isize(16)), (isize)0xedcba98765432170ull);

  CHECK_EQ(std2::wrapping_mul(u8(0xfe), u8(16)), u8(0xe0));
  CHECK_EQ(std2::wrapping_mul(u16(0xfedc), u16(16)), u16(0xedc0));
  CHECK_EQ(std2::wrapping_mul(u32(0xfedcba98u), u32(16)), u32(0xedcba980u));
  CHECK_EQ(std2::wrapping_mul(u64(0xfedcba9876543217ull), u64(16)), u64(0xedcba98765432170ull));
  CHECK_EQ(std2::wrapping_mul(usize(0xfedcba9876543217ull), usize(16)), usize(0xedcba98765432170ull));

  check_mul_no_wrap((i8)(u8)0xfe, i8(-1));
  check_mul_no_wrap((i16)(u16)0xfedc, i16(-1));
  check_mul_no_wrap((i32)0xfedcba98u, i32(-1));
  check_mul_no_wrap((i64)0xfedcba9876543217ull, i64(-1));
  check_mul_no_wrap((isize)0xfedcba9876543217ull, isize(-1));

  check_mul_no_wrap((i8)(u8)0xfe, i8(-2));
  check_mul_no_wrap((i16)(u16)0xfedc, i16(-2));
  check_mul_no_wrap((i32)0xfedcba98u, i32(-2));
  check_mul_no_wrap((i64)0xfedcba9876543217ull, i64(-2));
  check_mul_no_wrap((isize)0xfedcba98fedcba98ull, isize(-2));

  check_mul_no_wrap((i8)(u8)0xfe, i8(2));
  check_mul_no_wrap((i16)(u16)0xfedc, i16(2));
  check_mul_no_wrap((i32)0xfedcba98u, i32(2));
  check_mul_no_wrap((i64)0xfedcba9876543217ull, i64(2));
  check_mul_no_wrap((isize)0xfedcba98fedcba98ull, isize(2));

  check_mul_wraps((i8)(u8)0x80, i8(-1));
  check_mul_wraps((i16)(u16)0x8000, i16(-1));
  check_mul_wraps((i32)0x80000000u, i32(-1));
  check_mul_wraps((i64)0x8000000000000000ull, i64(-1));
  check_mul_wraps((isize)0x8000000000000000ull, isize(-1));
}

int main() safe {
  test_saturating_add_uint();
  test_saturating_sub_uint();
  test_saturating_add_int();
  test_saturating_sub_int();
  test_checked_add();
  test_checked_sub();
  test_checked_mul();
  wrapping_int_api();
  return 0;
}
