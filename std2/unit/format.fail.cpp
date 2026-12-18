// std2::format checks its format string against the arguments at compile
// time: too few arguments, a specification the type doesn't take, and a
// format string that is not a literal are all rejected.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void too_few(int n) safe {
  std2::string s = std2::format("{} {}", n); // expected-error {{call to consteval function 'std2::format_string<int>::format_string<6UL>' is not a constant expression}}
}

void wrong_spec(std2::string_view v) safe {
  std2::string s = std2::format("{:d}", v); // expected-error {{is not a constant expression}}
}

void unclosed(int n) safe {
  std2::string s = std2::format("{", n); // expected-error {{is not a constant expression}}
}

void not_a_literal(std2::string_view text, int n) safe {
  std2::string s = std2::format(text, n); // expected-error {{no matching function for call to 'format'}}
}
