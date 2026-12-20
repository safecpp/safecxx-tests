// A safe function may not read through a raw pointer its caller chose, since
// safe code can make one that dangles or is null. The string literal
// operators and source_location::current take raw pointers that are meant
// to come from the compiler (the literal's array, __builtin_FILE()); called
// by name from safe code they must be refused. The literal syntax and the
// defaulted current() stay usable. See UNSAFE_AUDIT.md, B1.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using namespace std2::literals::string_literals;

size_t view_of_freed_text() safe {
  std2::string s("dangling");
  const char* p = s.data();
  drp s;
  return operator""sv2(p, 8).size(); // expected-error-re {{{{.+}}}}
}

size_t string_from_null() safe {
  const char* p = nullptr;
  return operator""s2(p, 4).size(); // expected-error-re {{{{.+}}}}
}

void panic_with_freed_location() safe {
  std2::string s("dangling");
  const char* p = s.data();
  drp s;
  std2::panic("boom", std2::source_location::current(p, p, 1, 1)); // expected-error-re {{{{.+}}}}
}

// A location given by name is made at compile time, which reads each name
// to its terminator.
constexpr char unterminated[2] = { 'a', 'b' };
void named_locations() safe {
  std2::source_location a = std2::source_location::current("file.cpp", "fn", 1, 2);
  std2::source_location b = std2::source_location::current(unterminated, "fn", 1, 2); // expected-error {{call to consteval function 'std2::source_location::current' is not a constant expression}}
  std2::source_location c = std2::source_location::current(nullptr, "fn", 1, 2); // expected-error {{call to consteval function 'std2::source_location::current' is not a constant expression}}
}

// The literal syntax and the default location stay safe.
size_t literal_view() safe { return "text"sv2.size(); }
std2::string literal_string() safe { return "text"s2; }
std2::source_location here() safe { return std2::source_location::current(); }
