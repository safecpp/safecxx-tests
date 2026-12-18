// std2::parse for every integer and floating-point type: values, limits,
// signs, and each parse_error.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cfloat>
#include <climits>
#include <cmath>

#include "Inputs/check.h"

#feature on safety

using std2::parse_error;

// What parse<T> gives for text: 0 for a value, or 1 + the error.
template<class T>
int kind(std2::string_view text) safe {
  auto r = std2::parse<T>(text);
  if (r.is_ok()) return 0;
  return 1 + static_cast<int>((rel r).unwrap_err());
}

// NaN is the one value that differs from itself.
bool is_nan(double x) safe { return x != x; }

constexpr int empty = 1 + static_cast<int>(parse_error::empty);
constexpr int invalid = 1 + static_cast<int>(parse_error::invalid);
constexpr int overflow = 1 + static_cast<int>(parse_error::overflow);

void integers() safe {
  CHECK_EQ(std2::parse<int>("0").unwrap(), 0);
  CHECK_EQ(std2::parse<int>("42").unwrap(), 42);
  CHECK_EQ(std2::parse<int>("-42").unwrap(), -42);
  CHECK_EQ(std2::parse<int>("+42").unwrap(), 42);
  CHECK_EQ(std2::parse<int>("007").unwrap(), 7);
  CHECK_EQ(std2::parse<int>("-0").unwrap(), 0);
  CHECK_EQ(std2::parse<unsigned>("42").unwrap(), 42u);
  CHECK_EQ(std2::parse<unsigned>("+42").unwrap(), 42u);
  CHECK_EQ(std2::parse<long>("123456789012").unwrap(), 123456789012L);
  CHECK_EQ(std2::parse<short>("-5").unwrap(), static_cast<short>(-5));
  CHECK_EQ(std2::parse<signed char>("65").unwrap(), static_cast<signed char>(65));
  CHECK_EQ(std2::parse<unsigned char>("200").unwrap(), static_cast<unsigned char>(200));
  CHECK_EQ(std2::parse<std::size_t>("18446744073709551615").unwrap(), SIZE_MAX);
}

void integer_limits() safe {
  CHECK_EQ(std2::parse<signed char>("-128").unwrap(), static_cast<signed char>(SCHAR_MIN));
  CHECK_EQ(std2::parse<signed char>("127").unwrap(), static_cast<signed char>(SCHAR_MAX));
  CHECK_EQ(kind<signed char>("128"), overflow);
  CHECK_EQ(kind<signed char>("-129"), overflow);
  CHECK_EQ(std2::parse<unsigned char>("255").unwrap(), static_cast<unsigned char>(UCHAR_MAX));
  CHECK_EQ(kind<unsigned char>("256"), overflow);
  CHECK_EQ(std2::parse<short>("-32768").unwrap(), static_cast<short>(SHRT_MIN));
  CHECK_EQ(std2::parse<short>("32767").unwrap(), static_cast<short>(SHRT_MAX));
  CHECK_EQ(kind<short>("32768"), overflow);
  CHECK_EQ(kind<unsigned short>("65536"), overflow);
  CHECK_EQ(std2::parse<int>("-2147483648").unwrap(), INT_MIN);
  CHECK_EQ(std2::parse<int>("2147483647").unwrap(), INT_MAX);
  CHECK_EQ(kind<int>("2147483648"), overflow);
  CHECK_EQ(kind<int>("-2147483649"), overflow);
  CHECK_EQ(std2::parse<unsigned>("4294967295").unwrap(), UINT_MAX);
  CHECK_EQ(kind<unsigned>("4294967296"), overflow);
  CHECK_EQ(std2::parse<long long>("-9223372036854775808").unwrap(), LLONG_MIN);
  CHECK_EQ(std2::parse<long long>("9223372036854775807").unwrap(), LLONG_MAX);
  CHECK_EQ(kind<long long>("9223372036854775808"), overflow);
  CHECK_EQ(kind<long long>("-9223372036854775809"), overflow);
  CHECK_EQ(std2::parse<unsigned long long>("18446744073709551615").unwrap(), ULLONG_MAX);
  CHECK_EQ(kind<unsigned long long>("18446744073709551616"), overflow);
  CHECK_EQ(kind<int>("99999999999999999999999999999999999999"), overflow);
}

void integer_errors() safe {
  CHECK_EQ(kind<int>(""), empty);
  CHECK_EQ(kind<unsigned>(""), empty);
  CHECK_EQ(kind<int>("+"), invalid);
  CHECK_EQ(kind<int>("-"), invalid);
  CHECK_EQ(kind<int>("+-5"), invalid);
  CHECK_EQ(kind<int>("-+5"), invalid);
  CHECK_EQ(kind<int>("++5"), invalid);
  CHECK_EQ(kind<int>("--5"), invalid);
  CHECK_EQ(kind<int>(" 5"), invalid);
  CHECK_EQ(kind<int>("5 "), invalid);
  CHECK_EQ(kind<int>("5x"), invalid);
  CHECK_EQ(kind<int>("x5"), invalid);
  CHECK_EQ(kind<int>("5.0"), invalid);
  CHECK_EQ(kind<int>("1e3"), invalid);
  CHECK_EQ(kind<int>("0x10"), invalid);
  CHECK_EQ(kind<int>("1,000"), invalid);
  CHECK_EQ(kind<int>("1_000"), invalid);
  CHECK_EQ(kind<int>("٥"), invalid);       // a digit that isn't ASCII
  CHECK_EQ(kind<int>("abc"), invalid);
  // An unsigned type takes no minus sign.
  CHECK_EQ(kind<unsigned>("-1"), invalid);
  CHECK_EQ(kind<unsigned>("-0"), invalid);
  // A zero byte inside the text is junk like any other.
  CHECK_EQ(kind<int>(std2::string_view("5\0""6").substr(0, 2)), invalid);
  CHECK_EQ(kind<int>(std2::string_view("5\0""6")), invalid);
}

void floats() safe {
  CHECK_EQ(std2::parse<double>("0").unwrap(), 0.0);
  CHECK_EQ(std2::parse<double>("1.5").unwrap(), 1.5);
  CHECK_EQ(std2::parse<double>("-1.5").unwrap(), -1.5);
  CHECK_EQ(std2::parse<double>("+1.5").unwrap(), 1.5);
  CHECK_EQ(std2::parse<double>("1e3").unwrap(), 1000.0);
  CHECK_EQ(std2::parse<double>("1E3").unwrap(), 1000.0);
  CHECK_EQ(std2::parse<double>("1e-3").unwrap(), 0.001);
  CHECK_EQ(std2::parse<double>("1e+3").unwrap(), 1000.0);
  CHECK_EQ(std2::parse<double>(".5").unwrap(), 0.5);
  CHECK_EQ(std2::parse<double>("5.").unwrap(), 5.0);
  CHECK_EQ(std2::parse<double>("0.1").unwrap(), 0.1);
  CHECK_EQ(std2::parse<float>("0.1").unwrap(), 0.1f);
  CHECK_EQ(std2::parse<float>("16777216").unwrap(), 16777216.0f);
  CHECK_EQ(std2::parse<long double>("2.5").unwrap(), 2.5L);
  CHECK_EQ(std2::parse<double>("1.7976931348623157e308").unwrap(), DBL_MAX);
  double minus_zero = std2::parse<double>("-0").unwrap();
  CHECK_EQ(minus_zero, 0.0);
  CHECK(1.0 / minus_zero < 0.0);
}

void float_specials() safe {
  double zero = 0.0;
  double inf = 1.0 / zero;
  CHECK_EQ(std2::parse<double>("inf").unwrap(), inf);
  CHECK_EQ(std2::parse<double>("-inf").unwrap(), -inf);
  CHECK_EQ(std2::parse<double>("+inf").unwrap(), inf);
  CHECK_EQ(std2::parse<double>("infinity").unwrap(), inf);
  CHECK_EQ(std2::parse<double>("INF").unwrap(), inf);
  CHECK_EQ(std2::parse<double>("Infinity").unwrap(), inf);
  CHECK(is_nan(std2::parse<double>("nan").unwrap()));
  CHECK(is_nan(std2::parse<double>("NaN").unwrap()));
  CHECK(is_nan(std2::parse<float>("nan").unwrap()));
  // What to_string writes parses back.
  CHECK_EQ(std2::parse<double>(std2::to_string(inf).str()).unwrap(), inf);
  CHECK_EQ(std2::parse<double>(std2::to_string(-inf).str()).unwrap(), -inf);
  CHECK(is_nan(std2::parse<double>(std2::to_string(zero / zero).str()).unwrap()));
  // Too large for the type is infinity, too small is zero: no error.
  CHECK_EQ(std2::parse<double>("1e999").unwrap(), inf);
  CHECK_EQ(std2::parse<double>("-1e999").unwrap(), -inf);
  CHECK_EQ(std2::parse<double>("1e-999").unwrap(), 0.0);
  CHECK_EQ(std2::parse<float>("1e99").unwrap(), static_cast<float>(inf));
  CHECK_EQ(std2::parse<float>("1e-99").unwrap(), 0.0f);
}

void float_errors() safe {
  CHECK_EQ(kind<double>(""), empty);
  CHECK_EQ(kind<double>("+"), invalid);
  CHECK_EQ(kind<double>("-"), invalid);
  CHECK_EQ(kind<double>("."), invalid);
  CHECK_EQ(kind<double>("e5"), invalid);
  CHECK_EQ(kind<double>("1e"), invalid);
  CHECK_EQ(kind<double>("1.5x"), invalid);
  CHECK_EQ(kind<double>(" 1.5"), invalid);
  CHECK_EQ(kind<double>("1.5 "), invalid);
  CHECK_EQ(kind<double>("1,5"), invalid);
  CHECK_EQ(kind<double>("+-1.5"), invalid);
  CHECK_EQ(kind<double>("0x1p3"), invalid);
  CHECK_EQ(kind<double>("nan(1)"), invalid);
  CHECK_EQ(kind<double>("nan()"), invalid);
  CHECK_EQ(kind<double>("in"), invalid);
  CHECK_EQ(kind<double>("infinit"), invalid);
  CHECK_EQ(kind<double>("abc"), invalid);
  CHECK_EQ(kind<float>("1.5f"), invalid);
}

// Text cut from a longer string: only the view's units are read.
void from_a_cut() safe {
  std2::string_view line = "width=120;height=-8";
  CHECK_EQ(std2::parse<int>(line.substr(6, 3)).unwrap(), 120);
  CHECK_EQ(std2::parse<int>(line.substr(17)).unwrap(), -8);
  CHECK_EQ(kind<int>(line.substr(6, 4)), invalid);
  std2::string owned("3.25");
  CHECK_EQ(std2::parse<double>(owned.str()).unwrap(), 3.25);
}

// Every integer prints and parses back to itself at the edges.
void round_trip() safe {
  long long values[8] = { 0, 1, -1, 9, 10, -10, LLONG_MAX, LLONG_MIN };
  for (int i = 0; i < 8; ++i) {
    std2::string text = std2::to_string(values[i]);
    CHECK_EQ(std2::parse<long long>(text.str()).unwrap(), values[i]);
  }
  double doubles[6] = { 0.1, 1.0 / 3.0, 2.5e-10, 123456789.125, DBL_MIN, DBL_EPSILON };
  for (int i = 0; i < 6; ++i) {
    std2::string text = std2::to_string(doubles[i]);
    CHECK_EQ(std2::parse<double>(text.str()).unwrap(), doubles[i]);
  }
}

int main() safe {
  integers();
  integer_limits();
  integer_errors();
  floats();
  float_specials();
  float_errors();
  from_a_cut();
  round_trip();
  return 0;
}
