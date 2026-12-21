// A ref_cell whose value carries a lifetime: a shared borrow and a
// string_view. Its nested ref and ref_mut hold the value's lifetime as well
// as their borrow of the cell, so reading through them gives a value with
// the original lifetime, and replacing the value through a ref_mut stores a
// borrow the cell's type allows.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

int main() safe {
  int x = 1;
  int y = 2;
  std2::ref_cell<const int^> c(^const x);
  CHECK(**c.borrow() == 1);
  {
    auto r1 = c.borrow();
    auto r2 = cpy r1;
    CHECK(**r1 + **r2 == 2);
    CHECK(c.try_borrow_mut().is_none());
  }
  {
    auto m = c.borrow_mut();
    *mut m = ^const y;
    CHECK(c.try_borrow().is_none());
  }
  CHECK(**c.borrow() == 2);
  const int^ out = *c.borrow();
  CHECK(*out == 2);

  std2::string s("hello");
  std2::string t("world");
  std2::ref_cell<std2::string_view> v(s.str());
  CHECK((*v.borrow()).size() == 5);
  {
    auto m = v.borrow_mut();
    *mut m = t.str();
  }
  CHECK(*v.borrow() == std2::string_view("world"));
  return 0;
}
