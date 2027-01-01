// string_view's split_once, rsplit_once, split_whitespace, strip_prefix,
// strip_suffix, find_first_not_of, find_last_not_of, replace_all and is_ascii,
// the same on string, join, the ASCII tests, and parse in a base.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;
using std2::parse_error;

void split_once() safe {
  std2::pair<sv, sv> p = sv("key=a=b").split_once("=").or_panic();
  CHECK(p.first == "key" && p.second == "a=b");
  p = sv("key=a=b").rsplit_once("=").or_panic();
  CHECK(p.first == "key=a" && p.second == "b");
  p = sv("=").split_once("=").or_panic();
  CHECK(p.first.empty() && p.second.empty());
  CHECK(sv("none").split_once("=").is_none());
  CHECK(sv("").rsplit_once("=").is_none());
  // The pieces belong to the text, not to the separator.
  std2::string text("a--b");
  sv last("x");
  {
    std2::string dash("--");
    last = text.str().split_once(dash.str()).or_panic().second;
  }
  CHECK(last == "b");
}

void words() safe {
  std2::vector<sv> v{};
  for (sv w : sv("  one\ttwo \r\n thr\u00e9e ").split_whitespace()) mut v.push_back(w);
  CHECK(v.size() == 3);
  CHECK(v[0] == "one" && v[1] == "two" && v[2] == "thr\u00e9e");
  auto blank = sv(" \n ").split_whitespace();
  CHECK((mut blank.next()).is_none());
  auto none = sv("").split_whitespace();
  CHECK((mut none.next()).is_none());
}

constexpr void strip() safe {
  CHECK(sv("--name").strip_prefix("--").or_panic() == "name");
  CHECK(sv("name").strip_prefix("--").is_none());
  CHECK(sv("a.txt").strip_suffix(".txt").or_panic() == "a");
  CHECK(sv("a.txt").strip_suffix(".c").is_none());
  CHECK(sv("a").strip_prefix("a").or_panic().empty());
}

void search() safe {
  CHECK(sv("xxabxx").find_first_not_of("x") == 2);
  CHECK(sv("xxabxx").find_first_not_of("x", 4) == sv::npos);
  CHECK(sv("xxabxx").find_last_not_of("x") == 3);
  CHECK(sv("").find_last_not_of("x") == sv::npos);
  CHECK(sv("abc").is_ascii());
  CHECK(!sv("\u00e9").is_ascii());
  CHECK(sv("").is_ascii());
  std2::string s("00120");
  CHECK(s.find_first_not_of("0") == 2 && s.find_last_not_of("0") == 3 && s.is_ascii());
}

void replace() safe {
  CHECK(sv("a.b.c").replace_all(".", "::").str() == "a::b::c");
  CHECK(sv("aaa").replace_all("aa", "b").str() == "ba");
  CHECK(sv("abc").replace_all("x", "y").str() == "abc");
  CHECK(sv("abc").replace_all("b", "").str() == "ac");
  CHECK(std2::string("\u00e9t\u00e9").replace_all("\u00e9", "e").str() == "ete");
}

void joining() safe {
  std2::vector<std2::string> v{};
  CHECK(std2::join(v.iter(), ", ").str() == "");
  mut v.push_back(std2::string("a"));
  CHECK(std2::join(v.iter(), ", ").str() == "a");
  mut v.push_back(std2::string("b"));
  CHECK(std2::join(v.iter(), ", ").str() == "a, b");
  // Of views, here the words of another text.
  CHECK(std2::join(sv(" x  y ").split_whitespace(), " ").str() == "x y");
}

constexpr void ascii() safe {
  using namespace std2;
  CHECK(is_ascii_digit('7') && !is_ascii_digit('a') && !is_ascii_digit(U'\u0663'));
  CHECK(is_ascii_alphabetic('q') && is_ascii_alphabetic('Q') && !is_ascii_alphabetic('['));
  CHECK(is_ascii_alphanumeric('0') && !is_ascii_alphanumeric('_'));
  CHECK(is_ascii_hexdigit('F') && !is_ascii_hexdigit('g'));
  CHECK(is_ascii_whitespace('\v') && !is_ascii_whitespace('x'));
  CHECK(is_ascii_punctuation('_') && !is_ascii_punctuation(' ') && !is_ascii_punctuation('\x7f'));
  CHECK(is_ascii_uppercase(U'A') && is_ascii_lowercase(u8'z'));
  // The units of a character outside ASCII are negative as char.
  CHECK(!is_ascii_punctuation(static_cast<char>(0xc3)) && !is_ascii_alphabetic(static_cast<char>(0xe9)));
  CHECK(to_ascii_uppercase('a') == 'A' && to_ascii_lowercase('Z') == 'z' && to_ascii_uppercase('1') == '1');
  CHECK(to_digit('7').or_panic() == 7 && to_digit('8', 8).is_none());
  CHECK(to_digit('F', 16).or_panic() == 15 && to_digit(U'z', 36).or_panic() == 35);
  CHECK(to_digit('-').is_none());
}

void bases() safe {
  CHECK(std2::parse<int>("ff", 16).or_panic() == 255);
  CHECK(std2::parse<int>("-FF", 16).or_panic() == -255);
  CHECK(std2::parse<unsigned char>("+101", 2).or_panic() == 5);
  CHECK(std2::parse<long>("z", 36).or_panic() == 35);
  CHECK(std2::parse<int>("0x1f", 16).err_or_panic() == parse_error::invalid);
  CHECK(std2::parse<int>("12", 2).err_or_panic() == parse_error::invalid);
  CHECK(std2::parse<int>("", 16).err_or_panic() == parse_error::empty);
  CHECK(std2::parse<int>("+-1", 16).err_or_panic() == parse_error::invalid);
  CHECK(std2::parse<signed char>("80", 16).err_or_panic() == parse_error::overflow);
  CHECK(std2::parse<signed char>("800!", 16).err_or_panic() == parse_error::invalid);
}

void absolute() safe {
  CHECK(std2::abs(-5) == 5 && std2::abs(5u) == 5u && std2::abs(-2.5) == 2.5);
  CHECK(std2::checked_abs(-2147483647 - 1).is_none());
  CHECK(std2::checked_abs(static_cast<signed char>(-127)).or_panic() == 127);
  CHECK(std2::unsigned_abs(-2147483647 - 1) == 2147483648u);
  CHECK(std2::unsigned_abs(static_cast<signed char>(-128)) == 128);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(strip);
ALSO_CONSTANT(ascii);

int main() safe {
  split_once();
  words();
  strip();
  search();
  replace();
  joining();
  ascii();
  bases();
  absolute();
}
