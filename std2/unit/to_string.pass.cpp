// std2::to_string for integers, floating-point numbers and bool.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cfloat>
#include <climits>
#include <cmath>

#include "Inputs/check.h"

#feature on safety

bool is(const std2::string^ s, std2::string_view want) safe { return s.str() == want; }

void small_integers() safe {
  CHECK(is(std2::to_string(0), "0"));
  CHECK(is(std2::to_string(7), "7"));
  CHECK(is(std2::to_string(-7), "-7"));
  CHECK(is(std2::to_string(42u), "42"));
  CHECK(is(std2::to_string(1000000L), "1000000"));
  CHECK(is(std2::to_string(-1000000LL), "-1000000"));
  CHECK(is(std2::to_string(static_cast<short>(-3)), "-3"));
  CHECK(is(std2::to_string(static_cast<unsigned short>(3)), "3"));
  // signed and unsigned char are numbers here, not characters.
  CHECK(is(std2::to_string(static_cast<signed char>(65)), "65"));
  CHECK(is(std2::to_string(static_cast<unsigned char>(200)), "200"));
}

void integer_limits() safe {
  CHECK(is(std2::to_string(static_cast<signed char>(SCHAR_MIN)), "-128"));
  CHECK(is(std2::to_string(static_cast<signed char>(SCHAR_MAX)), "127"));
  CHECK(is(std2::to_string(static_cast<unsigned char>(UCHAR_MAX)), "255"));
  CHECK(is(std2::to_string(static_cast<short>(SHRT_MIN)), "-32768"));
  CHECK(is(std2::to_string(static_cast<short>(SHRT_MAX)), "32767"));
  CHECK(is(std2::to_string(static_cast<unsigned short>(USHRT_MAX)), "65535"));
  CHECK(is(std2::to_string(INT_MIN), "-2147483648"));
  CHECK(is(std2::to_string(INT_MAX), "2147483647"));
  CHECK(is(std2::to_string(UINT_MAX), "4294967295"));
  CHECK(is(std2::to_string(LLONG_MIN), "-9223372036854775808"));
  CHECK(is(std2::to_string(LLONG_MAX), "9223372036854775807"));
  CHECK(is(std2::to_string(ULLONG_MAX), "18446744073709551615"));
  CHECK(is(std2::to_string(LONG_MIN), "-9223372036854775808"));
  CHECK(is(std2::to_string(ULONG_MAX), "18446744073709551615"));
  CHECK(is(std2::to_string(static_cast<std::size_t>(0)), "0"));
}

void booleans() safe {
  CHECK(is(std2::to_string(true), "true"));
  CHECK(is(std2::to_string(false), "false"));
}

// The shortest digits that read back as the same value, never an exponent.
void floats() safe {
  CHECK(is(std2::to_string(0.0), "0"));
  CHECK(is(std2::to_string(-0.0), "-0"));
  CHECK(is(std2::to_string(1.0), "1"));
  CHECK(is(std2::to_string(-1.0), "-1"));
  CHECK(is(std2::to_string(1.5), "1.5"));
  CHECK(is(std2::to_string(-2.25), "-2.25"));
  CHECK(is(std2::to_string(0.1), "0.1"));
  CHECK(is(std2::to_string(0.1f), "0.1"));
  CHECK(is(std2::to_string(100.0), "100"));
  CHECK(is(std2::to_string(1e21), "1000000000000000000000"));
  CHECK(is(std2::to_string(1e-7), "0.0000001"));
  CHECK(is(std2::to_string(123456.789), "123456.789"));
  CHECK(is(std2::to_string(0.5f), "0.5"));
  CHECK(is(std2::to_string(2.5L), "2.5"));
  CHECK(is(std2::to_string(16777216.0f), "16777216"));
}

void float_extremes() safe {
  // The largest double has 309 digits, zeros after the shortest ones that
  // tell it from the others; the smallest positive one has 324 places.
  std2::string big = std2::to_string(DBL_MAX);
  CHECK_EQ(big.size(), 309u);
  CHECK(big.starts_with("17976931348623157"));
  CHECK_EQ(big.find('.'), std2::string::npos);
  std2::string negative = std2::to_string(-DBL_MAX);
  CHECK_EQ(negative.size(), 310u);
  CHECK(negative.starts_with("-1797"));
  std2::string tiny = std2::to_string(DBL_TRUE_MIN);
  CHECK(tiny.starts_with("0.000000"));
  CHECK(tiny.ends_with("5"));
  CHECK_EQ(tiny.size(), 326u);
  std2::string fbig = std2::to_string(FLT_MAX);
  CHECK_EQ(fbig.size(), 39u);
  CHECK(fbig.starts_with("34028235"));
  // Every one of these parses back to the value it came from.
  CHECK_EQ(std2::parse<double>(big.str()).or_panic(), DBL_MAX);
  CHECK_EQ(std2::parse<double>(tiny.str()).or_panic(), DBL_TRUE_MIN);
  CHECK_EQ(std2::parse<float>(fbig.str()).or_panic(), FLT_MAX);
}

void not_numbers() safe {
  double zero = 0.0;
  double inf = 1.0 / zero;
  double nan = zero / zero;
  CHECK(is(std2::to_string(inf), "inf"));
  CHECK(is(std2::to_string(-inf), "-inf"));
  CHECK(is(std2::to_string(nan), "NaN"));
  CHECK(is(std2::to_string(-nan), "NaN"));
  float finf = static_cast<float>(inf);
  CHECK(is(std2::to_string(finf), "inf"));
  CHECK(is(std2::to_string(static_cast<float>(nan)), "NaN"));
  long double linf = inf;
  CHECK(is(std2::to_string(linf), "inf"));
  CHECK(is(std2::to_string(-linf), "-inf"));
}

// The result is an ordinary string: it can be extended and compared.
void result_is_a_string() safe {
  std2::string s = std2::to_string(12);
  mut s += " items";
  CHECK(is(s, "12 items"));
  CHECK(std2::to_string(5) == std2::to_string(5));
  CHECK(std2::to_string(5) < std2::to_string(6));
}

int main() safe {
  small_integers();
  integer_limits();
  booleans();
  floats();
  float_extremes();
  not_numbers();
  result_is_a_string();
  return 0;
}
