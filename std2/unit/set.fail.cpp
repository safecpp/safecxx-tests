// std2::set: a key and an iterator it hands out keep the set borrowed,
// so it can't be changed while they are in use.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int read(const int^ v) safe { return *v; }

void range(std2::set<int>^ s, int from, int to) safe {
  auto keys = s.range(from, to); // expected-note {{shared borrow of '*s' created here}}
  mut s.insert(2); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  mut keys.next(); // expected-note {{borrow later used here, through 'keys'}}
}

void first_key(std2::set<int>^ s, int k) safe {
  const int^ smallest = s.first().or_panic(); // expected-note {{shared borrow of '*s' created here}}
  mut s.remove(k); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  read(smallest); // expected-note {{borrow later used here, through 'smallest'}}
}

void iter(std2::set<int>^ s) safe {
  auto it = s.iter(); // expected-note {{shared borrow of '*s' created here}}
  mut s.clear(); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void loop(std2::set<int>^ s) safe {
  for (const int^ k : s.iter()) { // expected-note {{shared borrow of '*s' created here}} expected-note {{borrow later used here, through '__iter1'}}
    mut s.insert(*k + 1); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  }
}

const int^ dangling(const int^ k) safe {
  std2::set<int> s{};
  mut s.insert(*k);
  return s.first().or_panic(); // expected-error {{cannot drop 's' while it is borrowed}} expected-note {{shared borrow of 's' created here}}
}

// None of this is an error.
void fine(std2::set<int>^ s) safe {
  int smallest = *s.first().or_panic();
  mut s.remove(smallest);
  int count = 0;
  for (const int^ k : s.iter()) count += *k;
  mut s.insert(count);
}
