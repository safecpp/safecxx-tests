// Borrow errors the algorithms rely on: swap needs two different objects,
// copy needs a destination that isn't also its source, and a slice being
// sorted can't be read through an earlier borrow.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void swap_with_itself() safe {
  int a = 1;
  std2::swap(^a, ^a); // expected-error {{cannot mutably borrow 'a' while it is mutably borrowed}} expected-note {{mutable borrow of 'a' created here}} expected-note {{borrow later used here}}
}

void swap_two_elements_of_one_vector() safe {
  std2::vector<int> v { 1, 2 };
  std2::swap(mut v[0], mut v[1]); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}} expected-note {{mutable borrow of 'v' created here}} expected-note {{borrow later used here}}
}

void copy_onto_itself() safe {
  std2::vector<int> v { 1, 2 };
  std2::copy(v.slice(), mut v.slice()); // expected-error {{cannot mutably borrow 'v' while it is borrowed}} expected-note {{shared borrow of 'v' created here}} expected-note {{borrow later used here}}
}

void sorted_while_borrowed() safe {
  std2::vector<int> v { 2, 1 };
  const int^ first = v.front(); // expected-note {{shared borrow of 'v' created here}}
  std2::sort(mut v.slice()); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = *first; // expected-note {{borrow later used here, through 'first'}}
}

void reversed_while_iterated() safe {
  std2::vector<int> v { 2, 1 };
  auto it = v.iter(); // expected-note {{shared borrow of 'v' created here}}
  std2::reverse(mut v.slice()); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void exchange_with_itself() safe {
  std2::string s("a");
  std2::string old = std2::exchange(^s, rel s); // expected-error {{cannot relocate 's' while it is mutably borrowed}} expected-note {{mutable borrow of 's' created here}} expected-note {{borrow later used here}}
}

void fine() safe {
  int a = 1, b = 2;
  std2::swap(^a, ^b);
  std2::vector<int> v { 2, 1 };
  std2::vector<int> w = cpy v;
  std2::copy(w.slice(), mut v.slice());
  int x = *v.front();
  std2::sort(mut v.slice());
}
