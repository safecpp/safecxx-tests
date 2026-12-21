// The plain print forms (print, println, eprint, eprintln of one value)
// reject the character types, which would print as numbers: println('a')
// would write 97. The format forms print them as text.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void characters(char c, char8_t c8, char16_t c16, char32_t c32, wchar_t w) safe {
  std2::println(c); // expected-error {{call to deleted function 'println': print a character with std2::println("{}", c) from <std2/format.h>}}
  std2::println('a'); // expected-error {{call to deleted function 'println'}}
  std2::println(c8); // expected-error {{call to deleted function 'println'}}
  std2::println(c16); // expected-error {{call to deleted function 'println'}}
  std2::println(c32); // expected-error {{call to deleted function 'println'}}
  std2::println(w); // expected-error {{call to deleted function 'println'}}
  std2::print(c); // expected-error {{call to deleted function 'print': print a character with std2::print("{}", c) from <std2/format.h>}}
  std2::print(c32); // expected-error {{call to deleted function 'print'}}
  std2::eprint(c16); // expected-error {{call to deleted function 'eprint': print a character with std2::eprint("{}", c) from <std2/format.h>}}
  std2::eprintln(w); // expected-error {{call to deleted function 'eprintln': print a character with std2::eprintln("{}", c) from <std2/format.h>}}
}

// bool, numbers of every other integer type, and a character converted to
// its number, print.
void numbers(signed char sc, unsigned char uc, short s, long long ll, bool b, char c) safe {
  std2::println(b);
  std2::print(b);
  std2::println(sc);
  std2::println(uc);
  std2::print(s);
  std2::eprintln(ll);
  std2::println(int(c));
}
