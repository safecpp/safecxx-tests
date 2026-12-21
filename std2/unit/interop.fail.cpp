// The conversions from std::basic_string_view and std::span into std2 are
// not safe: those types carry no lifetime, so nothing shows that what they
// point to still exists (a std::string_view made by to_std_view outlives
// the std2 string it views). The conversion from a borrow of a
// std::basic_string is safe, and is not reported.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>
#include <std2/interop.h>

void from_view(std::string_view v) safe {
  auto s = std2::from_std(v); // expected-error {{calling 'from_std<char>', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void from_span(std::span<const int> sp) safe {
  const [int; dyn]^ s = std2::from_std(sp); // expected-error {{calling 'from_std<int>', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void from_string(const std::string^ s) safe {
  std2::optional<std2::string> t = std2::from_std(s);
}
