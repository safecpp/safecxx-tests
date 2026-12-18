// A clone made through the cloneable interface is a separate value, so the
// original may change afterwards; a change while a borrow of the original is
// still to be cloned from is rejected.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void clone_is_separate() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  std2::vector<int> w = std2::clone(^const v);
  mut v.push_back(2);
  mut w.push_back(3);
}

void borrow_still_checked() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  const std2::vector<int>^ r = ^const v; // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  std2::vector<int> w = std2::clone(r); // expected-note {{borrow later used here, through 'r'}}
}
