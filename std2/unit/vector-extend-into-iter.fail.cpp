// An into_iterator owns its elements, so a range-for takes it only by
// value; and vector::extend takes only an iterator of the element type.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void iterated_through_borrow() safe {
  std2::vector<int> v;
  auto it = (rel v).into_iter();
  for (int x : ^it) (void)x;
  // expected-error@*:* {{an into_iterator can be iterated only by value}}
}

void wrong_item_type() safe {
  std2::vector<int> v;
  std2::vector<long> w;
  mut v.extend((rel w).into_iter()); // expected-error {{no matching member function for call to 'extend'}}
  // expected-note@*:* {{because '__is_same(typename impl<std2::into_iterator<long>, iterator>::item_type, int)' evaluated to false}}
  // expected-note@*:* 0+ {{}}
}
