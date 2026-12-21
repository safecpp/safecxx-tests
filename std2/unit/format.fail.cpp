// std2::format checks its format string against the arguments at compile
// time: too few arguments, a specification the type doesn't take, and a
// format string that is not a literal are all rejected. So is an argument
// that std::format would read through a pointer safe code can leave
// dangling: a std::string_view, a std::span, a const char*.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

#include <span>
#include <string_view>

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

void std_view(std::string_view v) safe {
  std2::string s = std2::format("{}", v); // expected-error {{no matching function for call to 'format'}}
}

void c_string(const char* p) safe {
  std2::string s = std2::format("{}", p); // expected-error {{no matching function for call to 'format'}}
}

void std_span(std::span<const int> v) safe {
  std2::println("{}", v); // expected-error {{no matching function for call to 'println'}}
}

void through_borrow(const std::string_view^ v) safe {
  std2::string s = std2::format("{}", v); // expected-error {{no matching function for call to 'format'}}
}

// expected-error@std2/format.h:* 3 {{an argument of std2::format must be a number, bool, char, std::string or pointer value, or implement std2::display}}
