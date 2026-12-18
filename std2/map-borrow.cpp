// A borrow from std2::map::get keeps the map borrowed, as in Rust: the map
// can't be changed while it lives. It borrows the map, not the key.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int use(std2::optional<const int^> v) safe {
  return match(v) -> int { .some(x) => *x; .none => 0; };
}

void change_while_borrowed() safe {
  std2::map<int, int> m{};
  mut m.insert(1, 10);
  int k = 1;
  std2::optional<const int^> v = m.get(k); // expected-note {{shared borrow of 'm' created here}}
  mut m.insert(2, 20); // expected-error {{cannot mutably borrow 'm' while it is borrowed}}
  use(rel v); // expected-note {{borrow later used here, through 'v'}}
}

int outlives_key() safe {
  std2::map<int, int> m{};
  mut m.insert(1, 10);
  std2::optional<const int^> v = .none;
  {
    int k = 1;
    v = m.get(k);
  }
  return use(rel v);
}
