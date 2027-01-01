// CTRE (apps/ctre), a library that matches regular expressions at compile
// time, called from constexpr safe functions: the text is a std2 view, a
// capture comes back as a view of the same text, the numbers in it are read
// with std2::parse, and the results go through optional, expected, match and
// 'return?'. One constant expression then runs CTRE's own constexpr code
// and Safe C++'s together.
//
// Each case is checked in a constant expression and again when the program
// runs.
// REQUIRES: safecxx, app-ctre
// RUN: %safecxx -std=c++20 -fsyntax-only -fconstexpr-steps=20000000 -Xclang -verify -I %apps/ctre/include %s
// RUN: %safecxx -std=c++20 -O1 -fconstexpr-steps=20000000 -I %apps/ctre/include %s -lstdc++ -o %t && %t
// expected-no-diagnostics

#include <ctre.hpp>
#include <string_view>
#include <cstdio>

#feature on safety
#include <std2.h>

constexpr auto date_pattern = ctll::fixed_string{"([0-9]{4})-([0-9]{2})-([0-9]{2})"};
constexpr auto word_pattern = ctll::fixed_string{"[a-z]+"};
constexpr auto pair_pattern = ctll::fixed_string{"([a-z]+)=([0-9]+)"};

// The part of text that a capture of n characters at offset covers. The
// offsets come from CTRE; the view is cut here, with std2's checks.
constexpr std2::string_view part(std2::string_view text, std::size_t offset,
                                 std::size_t n) safe {
  return text.substr(offset, n);
}

struct date { int year; int month; int day; };

enum class date_error { no_match, bad_number, out_of_range };

// The three captures of a date, as views of the text that was given.
constexpr std2::optional<(std2::string_view, std2::string_view, std2::string_view)>
date_parts(std2::string_view text) safe {
  std::size_t y = 0, m = 0, d = 0;
  // SAFETY: CTRE reads [data, data + size), which the view holds, and the
  // offsets it gives are within it.
  unsafe {
    std::string_view legacy(text.data(), text.size());
    auto found = ctre::match<date_pattern>(legacy);
    if (!found) return .none;
    y = static_cast<std::size_t>(found.get<1>().begin() - legacy.begin());
    m = static_cast<std::size_t>(found.get<2>().begin() - legacy.begin());
    d = static_cast<std::size_t>(found.get<3>().begin() - legacy.begin());
  }
  return .some((part(text, y, 4), part(text, m, 2), part(text, d, 2)));
}

constexpr std2::expected<int, date_error> number(std2::string_view digits) safe {
  return match(std2::parse<int>(digits)) -> std2::expected<int, date_error> {
    .ok(v) => .ok(v);
    .err(e) => .err(date_error::bad_number);
  };
}

constexpr std2::expected<date, date_error> parse_date(std2::string_view text) safe {
  auto parts = match(date_parts(text)) -> (std2::string_view, std2::string_view, std2::string_view) {
    .some(p) => p;
    .none => return .err(date_error::no_match);
  };
  int year = return? number(parts.0);
  int month = return? number(parts.1);
  int day = return? number(parts.2);
  if (month < 1 || month > 12 || day < 1 || day > 31) return .err(date_error::out_of_range);
  return .ok(date{year, month, day});
}

// A number that says what parse_date gave: the date, or minus the error.
constexpr int summary(std2::string_view text) safe {
  return match(parse_date(text)) -> int {
    .ok(d) => d.year * 10000 + d.month * 100 + d.day;
    .err(e) => -1 - static_cast<int>(e);
  };
}

// The words of a text, counted and measured, by searching again after each.
constexpr (int, int) words(std2::string_view text) safe {
  int count = 0;
  int letters = 0;
  std::size_t at = 0;
  while (at < text.size()) {
    std::size_t begin = 0, length = 0;
    std2::string_view rest = text.substr(at);
    // SAFETY: as in date_parts.
    unsafe {
      std::string_view legacy(rest.data(), rest.size());
      auto found = ctre::search<word_pattern>(legacy);
      if (!found) break;
      begin = static_cast<std::size_t>(found.begin() - legacy.begin());
      length = found.size();
    }
    ++count;
    letters += static_cast<int>(length);
    at += begin + length;
  }
  return (count, letters);
}

// "name=123": the value, if the name is the one asked for.
constexpr std2::optional<int> value_of(std2::string_view text, std2::string_view name) safe {
  std::size_t name_length = 0, value_at = 0, value_length = 0;
  // SAFETY: as in date_parts.
  unsafe {
    std::string_view legacy(text.data(), text.size());
    auto found = ctre::match<pair_pattern>(legacy);
    if (!found) return .none;
    name_length = found.get<1>().size();
    value_at = static_cast<std::size_t>(found.get<2>().begin() - legacy.begin());
    value_length = found.get<2>().size();
  }
  if (text.substr(0, name_length) != name) return .none;
  return match(std2::parse<int>(text.substr(value_at, value_length))) -> std2::optional<int> {
    .ok(v) => .some(v);
    .err(e) => .none;
  };
}

#define CASES(CASE) \
  CASE(summary("2026-12-18") == 20261218) \
  CASE(summary("0001-01-01") == 10101) \
  CASE(summary("2026-12-1") == -1) \
  CASE(summary("") == -1) \
  CASE(summary("2026-13-01") == -3) \
  CASE(summary("2026-00-10") == -3) \
  CASE(summary("2026-12-32") == -3) \
  CASE(summary("2026-12-18 ") == -1) \
  CASE(words("12 ab 34 cde f").0 == 3) \
  CASE(words("12 ab 34 cde f").1 == 6) \
  CASE(words("").0 == 0) \
  CASE(words("1234").0 == 0) \
  CASE(words("abc").1 == 3) \
  CASE(value_of("width=640", "width").unwrap_or(-1) == 640) \
  CASE(value_of("width=640", "height").is_none()) \
  CASE(value_of("width=", "width").is_none()) \
  CASE(value_of("width=99999999999", "width").is_none()) \
  CASE(value_of("Width=1", "Width").is_none())

#define IN_A_CONSTANT_EXPRESSION(...) static_assert(__VA_ARGS__);
CASES(IN_A_CONSTANT_EXPRESSION)

// Not inlined, so that the compiler can't work a case out beforehand.
[[gnu::noinline]] static int check(bool holds, const char* text) {
  if (!holds) std::printf("when run: %s\n", text);
  return holds ? 0 : 1;
}

int main() {
  int failed = 0;
#define WHEN_RUN(...) failed += check(__VA_ARGS__, #__VA_ARGS__);
  CASES(WHEN_RUN)
  return failed;
}
