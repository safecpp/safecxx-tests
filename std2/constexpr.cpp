// std2 in constant expressions: string views, optional and expected, slices
// and the algorithms on them, checked arithmetic, character tests, tuples
// and number parsing. The second run checks that an integer parses to the
// same result in a constant expression, which has its own code, as when the
// program runs.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -O1 -DRUN %s -lstdc++ -o %t && %t
// expected-no-diagnostics

#feature on safety
#include <std2.h>

// Text.
constexpr std2::string_view hello = "hello world";
static_assert(hello.size() == 11);
static_assert(hello.starts_with("hello") && hello.ends_with("world"));
static_assert(hello.substr(6, 5) == "world");
static_assert(hello.find("wor") == 6);
constexpr int digits(std2::string_view s) safe {
  int n = 0;
  for (std::size_t i = 0; i < s.size(); ++i)
    if (std2::is_ascii_digit(s.slice()[i])) ++n;
  return n;
}
static_assert(digits("a1b22c") == 3);

// optional and expected.
constexpr std2::optional<int> half(int n) safe {
  if (n % 2) return .none;
  return .some(n / 2);
}
static_assert(half(8).unwrap_or(0) == 4 && half(7).is_none());
constexpr std2::optional<int> quarter(int n) safe {
  int h = return? half(n);
  return half(h);
}
static_assert(quarter(8).unwrap_or(0) == 2 && quarter(6).is_none());
static_assert(std2::checked_add(2147483647, 1).is_none());
static_assert(std2::checked_add(1, 2).unwrap_or(0) == 3);

// Slices and algorithms.
constexpr [int; 4] numbers{1, 2, 3, 4};
constexpr int middle(const [int; dyn]^ s) safe {
  const [int; dyn]^ t = std2::subslice(s, 1, 3);
  return t[0] * 10 + t[1];
}
static_assert(middle(^const numbers) == 23);
constexpr int sorted() safe {
  [int; 5] a{5, 3, 1, 4, 2};
  {
    [int; dyn]^ s = ^a;
    std2::sort(s);
  }
  return a[0] * 10 + a[4];
}
static_assert(sorted() == 15);
static_assert(std2::min(3, 4) == 3 && std2::max(3, 4) == 4);

// Tuples.
constexpr (int, int) both() safe { return (1, 2); }
static_assert(both().0 + both().1 == 3);

// Numbers from text.
constexpr int number(std2::string_view s) safe {
  return match(std2::parse<int>(s)) -> int {
    .ok(v) => v;
    .err(e) => -1000 - static_cast<int>(e);
  };
}
static_assert(number("1234") == 1234 && number("-17") == -17 && number("+8") == 8);
static_assert(number("2147483647") == 2147483647 && number("-2147483648") == -2147483647 - 1);
static_assert(number("") == -1000 && number("12x") == -1001 && number("-") == -1001 &&
              number("+-1") == -1001 && number("2147483648") == -1002 &&
              number("99999999999x") == -1001);
static_assert(std2::parse<unsigned>("-1").is_err() && std2::parse<unsigned char>("255").is_ok() &&
              std2::parse<unsigned char>("256").is_err());

#ifdef RUN
#include <cstdio>
int main(int argc, char** argv) {
  // The same texts through the code that runs, which uses std::from_chars.
  static const char* const texts[] = {
      "1234", "-17", "+8", "2147483647", "-2147483648", "", "12x", "-", "+-1",
      "2147483648", "99999999999x", "0", "-0", "+", "007", " 1", "1 ", "--1"};
  constexpr int at_compile_time[] = {
      number("1234"), number("-17"), number("+8"), number("2147483647"),
      number("-2147483648"), number(""), number("12x"), number("-"),
      number("+-1"), number("2147483648"), number("99999999999x"), number("0"),
      number("-0"), number("+"), number("007"), number(" 1"), number("1 "),
      number("--1")};
  int bad = 0;
  for (int i = 0; i < 18; ++i) {
    std2::string_view text = std2::string_view(std2::slice_from_raw_parts(
        texts[i], __builtin_strlen(texts[i]) + static_cast<std::size_t>(argc - 1)));
    if (number(text) != at_compile_time[i]) {
      std::printf("'%s': %d when run, %d in a constant expression\n", texts[i],
                  number(text), at_compile_time[i]);
      ++bad;
    }
  }
  return bad;
}
#endif
