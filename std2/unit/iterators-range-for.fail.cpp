// A ranged-for over a container's iterator keeps the container borrowed:
// changing it inside the loop is rejected, as is changing a string while a
// piece split from it is in use.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void map_changed_in_loop() safe {
  std2::unordered_map<int, int> m{};
  mut m.insert(1, 10);
  for (const std2::map_entry<int, int>^ e : m.iter()) { // expected-note {{shared borrow of 'm' created here}} expected-note {{borrow later used here, through '__iter1'}}
    mut m.insert(e->key + 1, 0); // expected-error {{cannot mutably borrow 'm' while it is borrowed}}
  }
}

void set_changed_in_loop() safe {
  std2::unordered_set<int> s{};
  mut s.insert(1);
  for (const int^ k : s.iter()) { // expected-note {{shared borrow of 's' created here}} expected-note {{borrow later used here, through '__iter1'}}
    mut s.insert(*k + 1); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  }
}

void string_changed_in_loop() safe {
  std2::string text("a,b");
  for (std2::string_view piece : text.str().split(std2::string_view(","))) { // expected-note {{shared borrow of 'text' created here}}
    mut text.append(piece); // expected-error {{cannot mutably borrow 'text' while it is borrowed}} expected-note {{borrow later used here}}
  }
}
