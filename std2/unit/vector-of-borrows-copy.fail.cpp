// A copy of a vector of borrows (`cpy v`, std2::clone) has the lifetime of
// what the elements borrow, as the original does: it can be used after the
// original changes or is gone, and it cannot outlive the borrowed objects.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int copy_outlives_original() safe {
  int x = 1;
  std2::vector<const int^> w{};
  {
    std2::vector<const int^> v{};
    mut v.push_back(^const x);
    w = cpy v;
    std2::vector<const int^> u = std2::clone(v);
    mut v.push_back(^const x);
    (void)u.size();
  }
  return *w[0];
}

int copy_outlives_element() safe {
  std2::vector<const int^> w{};
  {
    int x = 1;
    std2::vector<const int^> v{};
    mut v.push_back(^const x); // expected-note {{shared borrow of 'x' created here}}
    w = cpy v;
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  return *w[0]; // expected-note {{borrow later used here}}
}
