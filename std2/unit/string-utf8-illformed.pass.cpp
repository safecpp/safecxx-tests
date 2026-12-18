// std2's UTF-8 validation refuses ill-formed sequences: overlong
// encodings, surrogates, code points above U+10FFFF and the lead bytes
// F5..FF. The cases are the "deny" lines of Rust's test_is_utf8
// (library/alloctests/tests/str.rs) plus the F5..F7 lead bytes.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -g %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

// The bytes of a literal that may not be UTF-8, without its terminator.
template<std::size_t N>
std2::vector<char> b(const char (&text)[N]) {
  std2::vector<char> v{};
  for (std::size_t i = 0; i + 1 < N; ++i) mut v.push_back(text[i]);
  return rel v;
}

bool is_ok(const std2::vector<char>^ bytes) safe {
  return std2::checked_string_view(bytes.slice()).is_some();
}

int main() {
  // Well-formed text is accepted.
  CHECK(is_ok(b("hello")));
  CHECK(is_ok(b("\xC2\x80")));
  CHECK(is_ok(b("\xED\x9F\xBF")));
  CHECK(is_ok(b("\xF4\x8F\xBF\xBF")));

  // Overlong encodings.
  CHECK(!is_ok(b("\xC0\x80")));
  CHECK(!is_ok(b("\xC0\xAE")));
  CHECK(!is_ok(b("\xE0\x80\x80")));
  CHECK(!is_ok(b("\xE0\x80\xAF")));
  CHECK(!is_ok(b("\xE0\x81\x81")));
  CHECK(!is_ok(b("\xF0\x82\x82\xAC")));

  // Above U+10FFFF.
  CHECK(!is_ok(b("\xF4\x90\x80\x80")));

  // Surrogates.
  CHECK(!is_ok(b("\xED\xA0\x80")));
  CHECK(!is_ok(b("\xED\xBF\xBF")));
  CHECK(!is_ok(b("A\xC3\xA9 \xED\xA0\x80 ")));

  // Lead bytes that start no code point.
  CHECK(!is_ok(b("\xF5\x80\x80\x80")));
  CHECK(!is_ok(b("\xF6\x80\x80\x80")));
  CHECK(!is_ok(b("\xF7\x80\x80\x80")));
  return 0;
}
