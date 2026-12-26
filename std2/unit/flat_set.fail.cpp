// std2::flat_set: the slice and the iterator it hands out keep the set borrowed,
// so it can't be changed while they are in use.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int read(const int^ v) safe { return *v; }

void slice(std2::flat_set<int>^ s) safe {
  const [int; dyn]^ keys = s.slice(); // expected-note {{shared borrow of '*s' created here}}
  mut s.insert(2); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  read(^const keys[0]); // expected-note {{borrow later used here, through 'keys'}}
}

void key_from_slice(std2::flat_set<int>^ s, int k) safe {
  const int^ smallest = ^const s.slice()[0]; // expected-note {{shared borrow of '*s' created here}}
  mut s.remove(k); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  read(smallest); // expected-note {{borrow later used here, through 'smallest'}}
}

void iter(std2::flat_set<int>^ s) safe {
  auto it = s.iter(); // expected-note {{shared borrow of '*s' created here}}
  mut s.clear(); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void loop(std2::flat_set<int>^ s) safe {
  for (const int^ k : s.iter()) { // expected-note {{shared borrow of '*s' created here}} expected-note {{borrow later used here, through '__iter1'}}
    mut s.insert(*k + 1); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  }
}

const int^ dangling(const int^ k) safe {
  std2::flat_set<int> s{};
  mut s.insert(*k);
  return ^const s.slice()[0]; // expected-error {{cannot drop 's' while it is borrowed}} expected-note {{shared borrow of 's' created here}}
}

// None of this is an error.
void fine(std2::flat_set<int>^ s) safe {
  int smallest = s.slice()[0];
  mut s.remove(smallest);
  int count = 0;
  for (const int^ k : s.iter()) count += *k;
  mut s.insert(count);
}
