// Uses of std2 strings and number text that don't compile: an implicit
// copy, an implicit allocation from a literal, a view of nothing, push on
// a string that isn't UTF-8, edits without 'mut', parse for types that
// aren't numbers, and mixing character types.
// The errors name std2::string, which the std2 module prints as
// std2::basic_string<char>: Clang leaves preferred_name out of modules.
// REQUIRES: safecxx, std2-header
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void take(std2::string s) safe;

// A copy allocates, so it has to be asked for.
void implicit_copy() safe {
  std2::string a("text");
  std2::string b = a; // expected-error {{implicit copy from an lvalue of type 'std2::string' (aka 'basic_string<char>') is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
  take(a); // expected-error {{implicit copy from an lvalue of type 'std2::string' (aka 'basic_string<char>') is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
  std2::string c = cpy a;
  take(rel a);
}

// So does making a string from a literal or a view.
void implicit_allocation() safe {
  std2::string a = "text"; // expected-error {{no viable conversion from 'const char[5]' to 'std2::string' (aka 'basic_string<char>')}}
  take("text"); // expected-error {{no matching function for call to 'take'}}
  std2::string_view v = "text";
  std2::string b = v; // expected-error {{no viable conversion from 'std2::string_view' (aka 'basic_string_view<char>') to 'std2::string' (aka 'basic_string<char>')}}
  std2::string c("text");
  std2::string d(v);
}

void empty_view() safe {
  std2::string_view v; // No value until one is assigned; see friction/declarations.cpp.
  std2::string_view w{}; // expected-error {{call to deleted constructor of 'std2::string_view' (aka 'basic_string_view<char>')}}
}

// push appends UTF-8, so only strings of one-byte units have it.
void push_wide() safe {
  std2::u16string s{};
  mut s.push(U'a'); // expected-error {{invalid reference to function 'push': constraints not satisfied}}
  std2::u32string t{};
  mut t.push(U'a'); // expected-error {{invalid reference to function 'push': constraints not satisfied}}
}

// Editing needs the string named for mutation.
void not_mutable() safe {
  std2::string s("a");
  s += "b"; // expected-error {{no viable overloaded '+='}}
  s.clear(); // expected-error {{calling non-const member function 'clear' requires the object in the mutable context; write 'mut' before the expression}}
  s.push(U'c'); // expected-error {{calling non-const member function 'push' requires the object in the mutable context; write 'mut' before the expression}}
  mut s.clear();
}

void edit_through_shared_borrow(const std2::string^ s) safe {
  mut s.clear(); // expected-error {{cannot initialize a parameter of type 'std2::string ^' with an rvalue of type 'const std2::string ^'}}
}

void not_numbers() safe {
  std2::parse<bool>("true"); // expected-error {{no matching function for call to 'parse'}}
  std2::parse<char>("c"); // expected-error {{no matching function for call to 'parse'}}
  std2::parse<std2::string>("text"); // expected-error {{no matching function for call to 'parse'}}
  std2::to_string(1);
  (void)std2::parse<int>("1");
}

// A view of one character type isn't a view of another.
void mixed_units() safe {
  std2::string_view narrow = "a";
  std2::u16string_view wide = u"a";
  bool same = narrow == wide; // expected-error {{invalid operands to binary expression ('std2::string_view' (aka 'basic_string_view<char>') and 'std2::u16string_view' (aka 'basic_string_view<char16_t>'))}}
  std2::string s("a");
  mut s += u"b"; // expected-error {{no viable overloaded '+='}}
  s.find(u"a"); // expected-error {{no matching member function for call to 'find'}}
  std2::u16string w = cpy s; // expected-error {{no viable conversion from 'basic_string<char>' to 'basic_string<char16_t>'}}
}
