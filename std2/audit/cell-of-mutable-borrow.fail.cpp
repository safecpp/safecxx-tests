// cell<T>::get returns a copy of the value, so T must be a type whose copies
// are independent. A mutable borrow is trivially copyable but unique: a
// cell<int^> would hand out any number of int^ to one object. A shared
// borrow is fine. See UNSAFE_AUDIT.md, B4.
// XFAIL: *
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void cell_of_mutable_borrow() safe {
  int x = 1;
  std2::cell<int^> c(^x); // expected-error-re {{{{.+}}}}
}

int cell_of_shared_borrow() safe {
  int x = 1;
  std2::cell<const int^> c(^const x);
  const int^ a = c.get();
  const int^ b = c.get();
  return *a + *b;
}
