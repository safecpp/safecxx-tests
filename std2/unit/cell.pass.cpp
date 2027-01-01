// std2::cell (get, set, replace) and std2::ref_cell (borrow, borrow_mut, the
// try forms, get_mut): the dynamic borrow count
// goes up and down with the guards and returns to free.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

struct point {
  int x;
  int y;
};

constexpr void cell_get_set() safe {
  std2::cell<int> c(1);
  CHECK_EQ(c.get(), 1);
  c.set(2);
  CHECK_EQ(c.get(), 2);
  // Through a shared borrow: that is the point of a cell.
  const std2::cell<int>^ shared = ^const c;
  shared.set(3);
  CHECK_EQ(c.get(), 3);
  CHECK_EQ(shared.get(), 3);
}

constexpr void cell_replace() safe {
  std2::cell<int> c(1);
  CHECK_EQ(c.replace(5), 1);
  CHECK_EQ(c.replace(6), 5);
  CHECK_EQ(c.get(), 6);
}

constexpr void cell_of_other_types() safe {
  std2::cell<bool> b(false);
  b.set(true);
  CHECK(b.get());
  std2::cell<point> p(point{1, 2});
  p.set(point{3, 4});
  CHECK_EQ(p.get().x, 3);
  point old = p.replace(point{5, 6});
  CHECK_EQ(old.y, 4);
  CHECK_EQ(p.get().y, 6);
  std2::cell<double> d(1.5);
  CHECK_EQ(d.get(), 1.5);
}

// Any number of shared guards at once; none of them allows a mutable one.
void ref_cell_shared() safe {
  std2::ref_cell<int> c(10);
  {
    auto a = c.borrow();
    auto b = c.borrow();
    CHECK_EQ(*a, 10);
    CHECK_EQ(*b, 10);
    CHECK(c.try_borrow().is_some());
    CHECK(c.try_borrow_mut().is_none());
    {
      auto third = c.borrow();
      CHECK_EQ(*third, 10);
    }
    CHECK(c.try_borrow_mut().is_none());
  }
  CHECK(c.try_borrow_mut().is_some());
}

// One mutable guard excludes every other guard, and writes through.
void ref_cell_mutable() safe {
  std2::ref_cell<int> c(1);
  {
    auto m = c.borrow_mut();
    CHECK_EQ(*m, 1);
    *mut m = 2;
    CHECK(c.try_borrow().is_none());
    CHECK(c.try_borrow_mut().is_none());
    const auto^ view = ^const m;
    CHECK_EQ(**view, 2);
  }
  CHECK_EQ(*c.borrow(), 2);
  CHECK(c.try_borrow().is_some());
  CHECK(c.try_borrow_mut().is_some());
}

// The guards from the try forms behave as the others and release the same
// way.
void ref_cell_try_guards() safe {
  std2::ref_cell<int> c(3);
  {
    auto m = c.try_borrow_mut().or_panic();
    *mut m = 4;
    CHECK(c.try_borrow().is_none());
  }
  {
    auto r = c.try_borrow().or_panic();
    CHECK_EQ(*r, 4);
    CHECK(c.try_borrow_mut().is_none());
  }
  CHECK(c.try_borrow_mut().is_some());
}

// With the cell itself borrowed mutably there is nothing to count.
void ref_cell_get_mut() safe {
  std2::ref_cell<int> c(5);
  *mut c.get_mut() = 6;
  CHECK_EQ(*c.borrow(), 6);
}

// The cell owns its value: dropped once, with the cell.
void ref_cell_owns() safe {
  {
    std2::ref_cell<unit::counted> c(unit::counted(1));
    CHECK_EQ(unit::live(), 1);
    {
      auto m = c.borrow_mut();
      mut (*mut m).value = 2;
    }
    CHECK_EQ((*c.borrow()).value, 2);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  std2::ref_cell<std2::string> s(std2::string("text"));
  {
    auto m = s.borrow_mut();
    mut (*mut m) += "!";
  }
  CHECK_EQ((*s.borrow()).size(), 5u);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(cell_get_set);
ALSO_CONSTANT(cell_replace);
ALSO_CONSTANT(cell_of_other_types);

int main() safe {
  cell_get_set();
  cell_replace();
  cell_of_other_types();
  ref_cell_shared();
  ref_cell_mutable();
  ref_cell_try_guards();
  ref_cell_get_mut();
  ref_cell_owns();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
