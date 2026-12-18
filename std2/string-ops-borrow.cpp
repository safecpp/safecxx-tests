// The views that std2::string's substr returns, and the borrows from
// vector's front and back, keep the container borrowed: it can't be changed
// while they are in use. std::string and std::vector leave these dangling.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

std::size_t use(std2::string_view v) safe { return v.size(); }

void edit_while_viewed() safe {
  std2::string s("hello world");
  std2::string_view word = s.substr(0, 5); // expected-note {{shared borrow of 's' created here}}
  mut s.erase(0, 6); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  use(word); // expected-note {{borrow later used here}}
}

void push_while_borrowed() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  const int^ first = v.front(); // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = *first; // expected-note {{borrow later used here}}
}

void fine() safe {
  std2::string s("hello world");
  std::size_t n = use(s.substr(0, 5));
  mut s.erase(0, n);
  std2::vector<int> v{};
  mut v.push_back(1);
  int x = *v.back();
  mut v.push_back(x);
}
