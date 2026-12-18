// A subslice borrows what its slice borrows: it can't outlive the elements,
// and a mutable one excludes every other use of them.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int outlives_the_vector() safe {
  std2::vector<int> outer { 1 };
  const [int; dyn]^ s = outer.slice();
  {
    std2::vector<int> v { 1, 2, 3 };
    s = std2::subslice(v.slice(), 1, 3); // expected-note {{shared borrow of 'v' created here}}
  } // expected-error {{cannot drop 'v' while it is borrowed}}
  return s[0]; // expected-note {{borrow later used here, through 's'}}
}

void two_mutable_halves() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  [int; dyn]^ low = std2::subslice(mut v.slice(), 0, 2); // expected-note {{mutable borrow of 'v' created here}}
  [int; dyn]^ high = std2::subslice(mut v.slice(), 2, 4); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  low[0] = high[0]; // expected-note {{borrow later used here, through 'low'}}
}

void read_while_written() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  [int; dyn]^ low = std2::subslice(mut v.slice(), 0, 2); // expected-note {{mutable borrow of 'v' created here}}
  int x = v[3]; // expected-error {{cannot borrow 'v' while it is mutably borrowed}}
  low[0] = x; // expected-note {{borrow later used here, through 'low'}}
}

void array_changed_while_sliced() safe {
  [int; 3] a { 1, 2, 3 };
  const [int; dyn]^ s = ^const a; // expected-note {{shared borrow of 'a' created here}}
  a[0] = 9; // expected-error {{while it is borrowed}}
  int x = s[0]; // expected-note {{borrow later used here, through 's'}}
}

void fine() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  int x = std2::subslice(v.slice(), 2, 4)[0];
  std2::subslice(mut v.slice(), 0, 2)[0] = x;
}
