// The borrows that get, first, last, peek and checked_substr return keep
// their source locked: changing the container while one is in use is a
// compile error, as it is for v[i].
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void vector_changed_while_get_borrowed() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  auto x = v.get(0); // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  bool has = x.is_some(); // expected-note {{borrow later used here, through 'x'}}
}

void vector_changed_while_last_mut_borrowed() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  auto x = mut v.last_mut(); // expected-note {{mutable borrow of 'v' created here}}
  mut v.clear(); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  bool has = x.is_some(); // expected-note {{borrow later used here, through 'x'}}
}

void deque_changed_while_first_borrowed() safe {
  std2::deque<int> d{};
  mut d.push_back(1);
  auto x = d.first(); // expected-note {{shared borrow of 'd' created here}}
  mut d.pop_front(); // expected-error {{cannot mutably borrow 'd' while it is borrowed}}
  bool has = x.is_some(); // expected-note {{borrow later used here, through 'x'}}
}

void stack_changed_while_peeked() safe {
  std2::stack<int> s{};
  mut s.push(1);
  auto x = s.peek(); // expected-note {{shared borrow of 's' created here}}
  mut s.pop(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  bool has = x.is_some(); // expected-note {{borrow later used here, through 'x'}}
}

void vector_changed_while_subslice_borrowed() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  auto part = std2::checked_subslice(v.slice(), 0, 1); // expected-note {{shared borrow of 'v' created here}}
  mut v.clear(); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  bool has = part.is_some(); // expected-note {{borrow later used here, through 'part'}}
}

void vector_changed_while_halves_borrowed() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  auto halves = std2::checked_split_at(mut v.slice(), 1); // expected-note {{mutable borrow of 'v' created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  bool has = halves.is_some(); // expected-note {{borrow later used here, through 'halves'}}
}

void string_changed_while_substr_borrowed() safe {
  std2::string s("abc");
  auto part = s.checked_substr(1); // expected-note {{shared borrow of 's' created here}}
  mut s.clear(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  bool has = part.is_some(); // expected-note {{borrow later used here, through 'part'}}
}
