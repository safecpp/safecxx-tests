// Translated from rust-lang/rust library/coretests/tests/num/main.rs,
// num/int_macros.rs, num/uint_macros.rs and num/dec2flt/mod.rs at commit
// 7814736. The originals are licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// Carries the tests of str::parse, which is std2::parse:
//   - main.rs, 5 of 17: from_str_issue7588, test_int_from_str_overflow,
//     test_leading_plus, test_invalid, test_empty.
//   - int_macros.rs, 1 of 41: test_from_str, for i8, i16, i32 and i64 as
//     the macro instantiates it.
//   - uint_macros.rs, 1 of 46: test_from_str, for u8, u16, u32 and u64.
//   - dec2flt/mod.rs, 14 of 14: ordinary, special_code_paths, large,
//     subnormals, infinity, zero, fast_path_correct, lonely_dot,
//     exponentiated_dot, lonely_sign, whitespace, nan, inf,
//     massive_exponent, each for f32 and f64.
//
// std2 has one parse_error::overflow where Rust has PosOverflow and
// NegOverflow, and parse_error::invalid is Rust's InvalidDigit.
//
// test_literal parses three spellings of each number in Rust: the literal's
// text and the number written with {:?} and with {:e}. Here it is two: the
// literal's text and std2::to_string of the number, which like {:?} is the
// shortest text that reads back as the same value.
//
// Not translated:
//   - main.rs (12): from_ascii_bytes_radix_panic and test_can_not_overflow
//     (std2 parses decimal only), test_infallible_try_from_int_error,
//     test_f32f64, and the eight macro-generated groups of From and TryFrom
//     conversion tests, which test the language's conversions.
//   - int_macros.rs test_from_str_radix and uint_macros.rs test_parse_bytes:
//     std2 parses decimal only. The other tests of those two files that
//     have a std2 counterpart are in num.pass.cpp.
//   - the i128, u128, isize and usize instantiations, which repeat the
//     64-bit ones, and the f16 lines.
//   - dec2flt's submodules (decimal, decimal_seq, float, lemire, parse),
//     which test the internals of Rust's parser.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -Wno-literal-range -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cstdint>
#include <limits>

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;
using std2::parse_error;

// Result<T, IntErrorKind> as one number: 0 for a value, or 1 + the error.
template<class T>
int kind(sv text) safe {
  auto r = std2::parse<T>(text);
  if (r.is_ok()) return 0;
  return 1 + static_cast<int>((rel r).err_or_panic());
}

constexpr int EMPTY = 1 + static_cast<int>(parse_error::empty);
constexpr int INVALID = 1 + static_cast<int>(parse_error::invalid);
constexpr int OVERFLOW_ = 1 + static_cast<int>(parse_error::overflow);

// test_parse::<T>(text, Ok(want))
template<class T>
void test_parse_ok(sv text, T want) safe {
  auto r = std2::parse<T>(text);
  CHECK(r.is_ok());
  CHECK((rel r).or_panic() == want);
}

// test_parse::<T>(text, Err(want))
template<class T>
void test_parse_err(sv text, int want) safe {
  CHECK_EQ(kind<T>(text), want);
}

// from_str::<T>(text) == None
template<class T>
bool is_none(sv text) safe { return kind<T>(text) != 0; }

using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

constexpr i32 I32_MIN = INT32_MIN;
constexpr i64 I64_MIN = INT64_MIN;
constexpr float F32_INFINITY = __builtin_inff();
constexpr double F64_INFINITY = __builtin_inf();

// num/main.rs

void from_str_issue7588() safe {
  CHECK(is_none<u8>("1000"));
  CHECK(is_none<i16>("80000"));
}

void test_int_from_str_overflow() safe {
  test_parse_ok<i8>("127", 127);
  test_parse_err<i8>("128", OVERFLOW_);

  test_parse_ok<i8>("-128", -128);
  test_parse_err<i8>("-129", OVERFLOW_);

  test_parse_ok<i16>("32767", 32767);
  test_parse_err<i16>("32768", OVERFLOW_);

  test_parse_ok<i16>("-32768", -32768);
  test_parse_err<i16>("-32769", OVERFLOW_);

  test_parse_ok<i32>("2147483647", 2147483647);
  test_parse_err<i32>("2147483648", OVERFLOW_);

  test_parse_ok<i32>("-2147483648", I32_MIN);
  test_parse_err<i32>("-2147483649", OVERFLOW_);

  test_parse_ok<i64>("9223372036854775807", 9223372036854775807);
  test_parse_err<i64>("9223372036854775808", OVERFLOW_);

  test_parse_ok<i64>("-9223372036854775808", I64_MIN);
  test_parse_err<i64>("-9223372036854775809", OVERFLOW_);
}

void test_leading_plus() safe {
  test_parse_ok<u8>("+127", 127);
  test_parse_ok<i64>("+9223372036854775807", 9223372036854775807);
}

void test_invalid() safe {
  test_parse_err<i8>("--129", INVALID);
  test_parse_err<i8>("++129", INVALID);
  test_parse_err<u8>("Съешь", INVALID);
  test_parse_err<u8>("123Hello", INVALID);
  test_parse_err<i8>("--", INVALID);
  test_parse_err<i8>("-", INVALID);
  test_parse_err<i8>("+", INVALID);
  test_parse_err<u8>("-1", INVALID);
}

void test_empty() safe {
  test_parse_err<u8>("", EMPTY);
}

// num/int_macros.rs

template<class T>
void test_from_str_signed() safe {
  test_parse_ok<T>("0", static_cast<T>(0));
  test_parse_ok<T>("3", static_cast<T>(3));
  test_parse_ok<T>("10", static_cast<T>(10));
  test_parse_ok<i32>("123456789", 123456789);
  test_parse_ok<T>("00100", static_cast<T>(100));

  test_parse_ok<T>("-1", static_cast<T>(-1));
  test_parse_ok<T>("-3", static_cast<T>(-3));
  test_parse_ok<T>("-10", static_cast<T>(-10));
  test_parse_ok<i32>("-123456789", -123456789);
  test_parse_ok<T>("-00100", static_cast<T>(-100));

  CHECK(is_none<T>(""));
  CHECK(is_none<T>(" "));
  CHECK(is_none<T>("x"));
}

// num/uint_macros.rs

template<class T>
void test_from_str_unsigned() safe {
  test_parse_ok<T>("0", static_cast<T>(0));
  test_parse_ok<T>("3", static_cast<T>(3));
  test_parse_ok<T>("10", static_cast<T>(10));
  test_parse_ok<u32>("123456789", 123456789u);
  test_parse_ok<T>("00100", static_cast<T>(100));

  CHECK(is_none<T>(""));
  CHECK(is_none<T>(" "));
  CHECK(is_none<T>("x"));
}

// num/dec2flt/mod.rs

void parse_both(sv input, double x64, float x32) safe {
  test_parse_ok<double>(input, x64);
  test_parse_ok<float>(input, x32);

  std2::string neg_input("-");
  mut neg_input.append(input);
  test_parse_ok<double>(neg_input.str(), -x64);
  test_parse_ok<float>(neg_input.str(), -x32);
}

void test_literal(sv text, double x64, float x32) safe {
  parse_both(text, x64, x32);
  std2::string shortest = std2::to_string(x64);
  parse_both(shortest.str(), x64, x32);
}

// A literal that serves as a double and, with an f suffix, as a float.
#define TEST_LITERAL(x) test_literal(#x, x, x##f)

void ordinary() safe {
  TEST_LITERAL(1.0);
  TEST_LITERAL(3e-5);
  TEST_LITERAL(0.1);
  TEST_LITERAL(12345.);
  TEST_LITERAL(0.9999999);
  TEST_LITERAL(2.2250738585072014e-308);
}

void special_code_paths() safe {
  TEST_LITERAL(36893488147419103229.0);
  TEST_LITERAL(101e-33);
  TEST_LITERAL(1e23);
  TEST_LITERAL(2075e23);
  TEST_LITERAL(8713e-23);
}

void large() safe {
  TEST_LITERAL(1e300);
  TEST_LITERAL(123456789.34567e250);
  TEST_LITERAL(943794359898089732078308743689303290943794359843568973207830874368930329.);
}

void subnormals() safe {
  TEST_LITERAL(5e-324);
  TEST_LITERAL(91e-324);
  TEST_LITERAL(1e-322);
  TEST_LITERAL(13245643e-320);
  TEST_LITERAL(2.22507385851e-308);
  TEST_LITERAL(2.1e-308);
  TEST_LITERAL(4.9406564584124654e-324);
}

void infinity() safe {
  TEST_LITERAL(1e400);
  TEST_LITERAL(1e309);
  TEST_LITERAL(2e308);
  TEST_LITERAL(1.7976931348624e308);
}

void zero() safe {
  TEST_LITERAL(0.0);
  TEST_LITERAL(1e-325);
  TEST_LITERAL(1e-326);
  TEST_LITERAL(1e-500);
}

void fast_path_correct() safe {
  TEST_LITERAL(1.448997445238699);
}

void lonely_dot() safe {
  CHECK(is_none<float>("."));
  CHECK(is_none<double>("."));
}

void exponentiated_dot() safe {
  CHECK(is_none<float>(".e0"));
  CHECK(is_none<double>(".e0"));
}

void lonely_sign() safe {
  CHECK(is_none<float>("-"));
  CHECK(is_none<double>("+"));
}

void whitespace() safe {
  CHECK(is_none<float>(" 1.0"));
  CHECK(is_none<double>("1.0 "));
}

// NaN is the one value that differs from itself.
template<class T>
bool parses_to_nan(sv text) safe {
  auto r = std2::parse<T>(text);
  if (!r.is_ok()) return false;
  T x = (rel r).or_panic();
  return x != x;
}

void nan() safe {
  CHECK(parses_to_nan<float>("NaN"));
  CHECK(parses_to_nan<float>("-NaN"));

  CHECK(parses_to_nan<double>("NaN"));
  CHECK(parses_to_nan<double>("-NaN"));
}

void inf() safe {
  test_parse_ok<float>("inf", F32_INFINITY);
  test_parse_ok<float>("-inf", -F32_INFINITY);

  test_parse_ok<double>("inf", F64_INFINITY);
  test_parse_ok<double>("-inf", -F64_INFINITY);
}

void massive_exponent() safe {
  // i32::MAX followed by 000
  test_parse_ok<float>("1e2147483647000", F32_INFINITY);
  test_parse_ok<float>("1e-2147483647000", 0.0f);

  // i64::MAX followed by 000
  test_parse_ok<double>("1e9223372036854775807000", F64_INFINITY);
  test_parse_ok<double>("1e-9223372036854775807000", 0.0);
}

int main() safe {
  from_str_issue7588();
  test_int_from_str_overflow();
  test_leading_plus();
  test_invalid();
  test_empty();

  test_from_str_signed<i8>();
  test_from_str_signed<i16>();
  test_from_str_signed<i32>();
  test_from_str_signed<i64>();

  test_from_str_unsigned<u8>();
  test_from_str_unsigned<u16>();
  test_from_str_unsigned<u32>();
  test_from_str_unsigned<u64>();

  ordinary();
  special_code_paths();
  large();
  subnormals();
  infinity();
  zero();
  fast_path_correct();
  lonely_dot();
  exponentiated_dot();
  lonely_sign();
  whitespace();
  nan();
  inf();
  massive_exponent();
  return 0;
}
