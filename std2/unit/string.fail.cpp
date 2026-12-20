// A std2::string stays borrowed while a view or slice of its text is in
// use, so it can't be edited, relocated or dropped under one; and a string
// that was relocated can't be used again. std::string leaves the view
// dangling in each of these.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

std::size_t use(std2::string_view v) safe { return v.size(); }

void str() safe {
  std2::string s("text");
  std2::string_view v = s.str(); // expected-note {{shared borrow of 's' created here}}
  mut s += "!"; // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

void conversion() safe {
  std2::string s("text");
  std2::string_view v = s; // expected-note {{shared borrow of 's' created here}}
  mut s.clear(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

void slice() safe {
  std2::string s("text");
  const [char; dyn]^ units = s.slice(); // expected-note {{shared borrow of 's' created here}}
  mut s.reserve(100); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  char c = units[0]; // expected-note {{borrow later used here, through 'units'}}
}

void substr() safe {
  std2::string s("hello world");
  std2::string_view word = s.substr(0, 5); // expected-note {{shared borrow of 's' created here}}
  mut s.erase(0, 6); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(word); // expected-note {{borrow later used here, through 'word'}}
}

void trim() safe {
  std2::string s(" a ");
  std2::string_view inner = s.trim(); // expected-note {{shared borrow of 's' created here}}
  mut s.insert(0, " "); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(inner); // expected-note {{borrow later used here, through 'inner'}}
}

void trim_start() safe {
  std2::string s(" a");
  std2::string_view inner = s.trim_start(); // expected-note {{shared borrow of 's' created here}}
  mut s.replace(0, 1, ""); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(inner); // expected-note {{borrow later used here, through 'inner'}}
}

void trim_end() safe {
  std2::string s("a ");
  std2::string_view inner = s.trim_end(); // expected-note {{shared borrow of 's' created here}}
  mut s.pop_back(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(inner); // expected-note {{borrow later used here, through 'inner'}}
}

void pushed_while_viewed() safe {
  std2::string s("a");
  std2::string_view v = s.str(); // expected-note {{shared borrow of 's' created here}}
  mut s.push(U'b'); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

// Relocating the string would leave the view looking at the old object.
void relocated_while_viewed() safe {
  std2::string s("text");
  std2::string_view v = s.str(); // expected-note {{shared borrow of 's' created here}}
  std2::string moved = rel s; // expected-error {{cannot relocate 's' while it is borrowed}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

void dropped_while_viewed() safe {
  std2::string s("text");
  std2::string_view v = s.str(); // expected-note {{shared borrow of 's' created here}}
  drp s; // expected-error {{cannot drop 's' while it is borrowed}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

// A view of a local string can't be returned in place of one of the
// caller's.
auto returned/(a)(std2::string_view/a other) safe -> std2::string_view/a {
  std2::string s("local");
  return s.str(); // expected-error {{cannot drop 's' while it is borrowed}} // expected-note {{shared borrow of 's' created here}}
}

// The view of a temporary string ends with the statement.
void temporary() safe {
  std2::string_view v = std2::string("temporary").str(); // expected-error {{cannot drop a temporary while it is borrowed}} // expected-note {{shared borrow of a temporary created here}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

// The view of the sum of two strings is a view of a temporary too.
void temporary_sum() safe {
  std2::string a("a");
  std2::string_view v = (a + "b").str(); // expected-error {{cannot drop a temporary while it is borrowed}} // expected-note {{shared borrow of a temporary created here}} // expected-error {{a temporary goes out of scope while it is still borrowed}} // expected-note {{shared borrow of a temporary created here}}
  use(v); // expected-note {{borrow later used here, through 'v'}} // expected-note {{borrow later used here, through 'v'}}
}

void used_after_relocation() safe {
  std2::string s("text");
  std2::string moved = rel s; // expected-note {{'s' relocated here}}
  use(s.str()); // expected-error {{cannot use 's' of type 'std2::string' (aka 'basic_string<char>') after it was relocated}}
}

void appended_after_relocation() safe {
  std2::string s("text");
  std2::string moved = rel s; // expected-note {{'s' relocated here}}
  mut s += "!"; // expected-error {{cannot use 's' of type 'std2::string' (aka 'basic_string<char>') after it was relocated}}
}

// Reading through views doesn't stop other readers, and a string may be
// edited once the views of it are no longer used.
void fine() safe {
  std2::string s("some text");
  std2::string_view a = s.str();
  std2::string_view b = s.substr(0, 4);
  std::size_t n = use(a) + use(b) + s.size();
  mut s.erase(0, n > 4 ? 4 : 0);
  std2::string copy = cpy s;
  std2::string moved = rel s;
  use(copy.str());
  use(moved.str());
}
