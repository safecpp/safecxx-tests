// Translated from rust-lang/rust library/alloctests/tests/num.rs and
// library/coretests/tests/fmt/num.rs at commit 7814736. The originals are
// licensed under MIT or Apache-2.0; this translation is under the same
// terms.
//
// Carries the tests of an integer's to_string and of its {} form, which
// are std2::to_string:
//   - alloctests num.rs, 8 of 12: test_i8_to_string, test_i16_to_string,
//     test_i32_to_string, test_i64_to_string, test_u8_to_string,
//     test_u16_to_string, test_u32_to_string, test_u64_to_string. Of
//     assert_nb's three assertions the one kept is that the text parses
//     back to the value; the other two compare to_string with format! and
//     NumBuffer, which std2 does not have.
//   - fmt/num.rs, the {} lines of 4 of its 10 tests: test_format_int_zero,
//     test_format_int_one, test_format_int_misc, test_format_int_limits.
//
// Not translated:
//   - alloctests num.rs (4): the isize and usize tests, which repeat the
//     64-bit ones, and the i128 and u128 tests; std2::to_string takes the
//     standard integer types.
//   - fmt/num.rs: every line with a format other than {} ({:?}, {:b},
//     {:o}, {:x}, {:X}, {:e}, {:E}, widths, flags), the i128 and u128
//     lines, and the 6 tests made only of such lines
//     (test_format_int_exp_limits, test_format_int_exp_precision,
//     test_format_int_flags, test_format_int_sign_padding,
//     test_format_debug_hex, test_rt_width_too_long).
//   - fmt/float.rs: it has no {} assertion; every one gives a precision,
//     {:e} or {:?}.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cstdint>

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;

using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

// alloctests/tests/num.rs

template<class T>
void assert_nb(T value) safe {
  std2::string s = std2::to_string(value);
  auto ret = std2::parse<T>(s.str());
  CHECK(ret.is_ok());
  CHECK((rel ret).or_panic() == value);
}

template<class T>
void uint_to_s(T min, T max) safe {
  assert_nb<T>(min);
  assert_nb<T>(max);
  assert_nb<T>(static_cast<T>(1));
  assert_nb<T>(static_cast<T>(min / 2));
  assert_nb<T>(static_cast<T>(max / 2));
}

template<class T>
void int_to_s(T min, T max) safe {
  assert_nb<T>(min);
  assert_nb<T>(max);
  assert_nb<T>(static_cast<T>(1));
  assert_nb<T>(static_cast<T>(0));
  assert_nb<T>(static_cast<T>(-1));
  assert_nb<T>(static_cast<T>(min / 2));
  assert_nb<T>(static_cast<T>(max / 2));
}

// coretests/tests/fmt/num.rs

void test_format_int_zero() safe {
  CHECK(std2::to_string(0) == sv("0"));
  CHECK(std2::to_string(static_cast<u32>(0)) == sv("0"));
}

void test_format_int_one() safe {
  CHECK(std2::to_string(static_cast<std::ptrdiff_t>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<i8>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<i16>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<i32>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<i64>(1)) == sv("1"));

  CHECK(std2::to_string(static_cast<std::size_t>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<u8>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<u16>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<u32>(1)) == sv("1"));
  CHECK(std2::to_string(static_cast<u64>(1)) == sv("1"));

  CHECK(std2::to_string(static_cast<std::ptrdiff_t>(-1)) == sv("-1"));
  CHECK(std2::to_string(static_cast<i8>(-1)) == sv("-1"));
  CHECK(std2::to_string(static_cast<i16>(-1)) == sv("-1"));
  CHECK(std2::to_string(static_cast<i32>(-1)) == sv("-1"));
  CHECK(std2::to_string(static_cast<i64>(-1)) == sv("-1"));
}

void test_format_int_misc() safe {
  CHECK(std2::to_string(55) == sv("55"));
}

void test_format_int_limits() safe {
  CHECK(std2::to_string(static_cast<i8>(INT8_MIN)) == sv("-128"));
  CHECK(std2::to_string(static_cast<i8>(INT8_MAX)) == sv("127"));
  CHECK(std2::to_string(static_cast<i16>(INT16_MIN)) == sv("-32768"));
  CHECK(std2::to_string(static_cast<i16>(INT16_MAX)) == sv("32767"));
  CHECK(std2::to_string(static_cast<i32>(INT32_MIN)) == sv("-2147483648"));
  CHECK(std2::to_string(static_cast<i32>(INT32_MAX)) == sv("2147483647"));
  CHECK(std2::to_string(static_cast<i64>(INT64_MIN)) == sv("-9223372036854775808"));
  CHECK(std2::to_string(static_cast<i64>(INT64_MAX)) == sv("9223372036854775807"));

  CHECK(std2::to_string(static_cast<u8>(UINT8_MAX)) == sv("255"));
  CHECK(std2::to_string(static_cast<u16>(UINT16_MAX)) == sv("65535"));
  CHECK(std2::to_string(static_cast<u32>(UINT32_MAX)) == sv("4294967295"));
  CHECK(std2::to_string(static_cast<u64>(UINT64_MAX)) == sv("18446744073709551615"));
}

int main() safe {
  int_to_s<i8>(INT8_MIN, INT8_MAX);       // test_i8_to_string
  int_to_s<i16>(INT16_MIN, INT16_MAX);    // test_i16_to_string
  int_to_s<i32>(INT32_MIN, INT32_MAX);    // test_i32_to_string
  int_to_s<i64>(INT64_MIN, INT64_MAX);    // test_i64_to_string
  uint_to_s<u8>(0, UINT8_MAX);            // test_u8_to_string
  uint_to_s<u16>(0, UINT16_MAX);          // test_u16_to_string
  uint_to_s<u32>(0, UINT32_MAX);          // test_u32_to_string
  uint_to_s<u64>(0, UINT64_MAX);          // test_u64_to_string

  test_format_int_zero();
  test_format_int_one();
  test_format_int_misc();
  test_format_int_limits();
  return 0;
}
