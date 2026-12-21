// What a std2::string_view was cut from stays borrowed while the view, or
// anything made from it, is in use: substr, trim, slice, split, lines,
// chars and checked_string_view all carry the lifetime of the text.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

std::size_t use(std2::string_view v) safe { return v.size(); }

void view_of_changed_vector() safe {
  std2::vector<char> bytes{};
  mut bytes.push_back('a');
  std2::string_view v(bytes.slice()); // expected-note {{shared borrow of 'bytes' created here}}
  mut bytes.push_back('b'); // expected-error {{cannot mutably borrow 'bytes' while it is borrowed}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

void checked_view_of_changed_vector() safe {
  std2::vector<char> bytes{};
  mut bytes.push_back('a');
  auto v = std2::checked_string_view(bytes.slice()); // expected-note {{shared borrow of 'bytes' created here}}
  mut bytes.clear(); // expected-error {{cannot mutably borrow 'bytes' while it is borrowed}}
  use((rel v).or_panic()); // expected-note {{borrow later used here, through 'v'}}
}

void substr_of_view() safe {
  std2::string s("hello world");
  std2::string_view whole = s; // expected-note {{shared borrow of 's' created here}}
  std2::string_view word = whole.substr(0, 5);
  mut s.clear(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(word); // expected-note {{borrow later used here, through 'word'}}
}

void trim_of_view() safe {
  std2::string s("  padded  ");
  std2::string_view whole = s; // expected-note {{shared borrow of 's' created here}}
  std2::string_view inner = whole.trim();
  mut s += "!"; // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(inner); // expected-note {{borrow later used here, through 'inner'}}
}

void trim_start_of_view() safe {
  std2::string s("  padded");
  std2::string_view inner = s.str().trim_start(); // expected-note {{shared borrow of 's' created here}}
  mut s += "!"; // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(inner); // expected-note {{borrow later used here, through 'inner'}}
}

void trim_end_of_view() safe {
  std2::string s("padded  ");
  std2::string_view inner = s.str().trim_end(); // expected-note {{shared borrow of 's' created here}}
  mut s += "!"; // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(inner); // expected-note {{borrow later used here, through 'inner'}}
}

void slice_of_view() safe {
  std2::string s("abc");
  const [char; dyn]^ units = s.str().slice(); // expected-note {{shared borrow of 's' created here}}
  mut s.erase(0, 1); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  char c = units[0]; // expected-note {{borrow later used here, through 'units'}}
}

void split_of_view() safe {
  std2::string s("a,b");
  auto pieces = s.str().split(","); // expected-note {{shared borrow of 's' created here}}
  mut s.clear(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut pieces.next(); // expected-note {{borrow later used here, through 'pieces'}}
}

// A piece outlives the iterator that produced it, but not the text.
void piece_of_split() safe {
  std2::string s("a,b");
  std2::string_view first = "";
  {
    auto pieces = s.str().split(","); // expected-note {{shared borrow of 's' created here}}
    first = mut pieces.next().or_panic();
  }
  mut s.clear(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(first); // expected-note {{borrow later used here, through 'first'}}
}

void lines_of_view() safe {
  std2::string s("a\nb");
  auto lines = s.str().lines(); // expected-note {{shared borrow of 's' created here}}
  mut s.insert(0, "x"); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut lines.next(); // expected-note {{borrow later used here, through 'lines'}}
}

void line_of_lines() safe {
  std2::string s("a\nb");
  auto lines = s.str().lines(); // expected-note {{shared borrow of 's' created here}}
  std2::string_view first = mut lines.next().or_panic();
  mut s.clear(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(first); // expected-note {{borrow later used here, through 'first'}}
}

void chars_of_view() safe {
  std2::string s("abc");
  auto chars = s.str().chars(); // expected-note {{shared borrow of 's' created here}}
  mut s.push(U'd'); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut chars.next(); // expected-note {{borrow later used here, through 'chars'}}
}

// A view may not outlive the string it looks at.
void view_of_inner_string() safe {
  std2::string_view v = "static";
  {
    std2::string inner("inner");
    v = inner.str(); // expected-note {{shared borrow of 'inner' created here}}
  } // expected-error {{cannot drop 'inner' while it is borrowed}}
  use(v); // expected-note {{borrow later used here, through 'v'}}
}

// Views of literals borrow nothing, and a view may be used again once the
// change is over.
void fine() safe {
  std2::string_view lit = "literal";
  std2::string s("text");
  std2::string_view cut = lit.substr(0, 3);
  mut s.clear();
  use(cut);
  std::size_t n = use(s.str().trim());
  mut s.reserve(n);
  auto pieces = lit.split("t");
  mut s += "more";
  mut pieces.next();
}
