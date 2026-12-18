// Translated from rust-lang/rust library/coretests/tests/cell.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 13 of the file's 39 tests are translated, 12 here and the #[should_panic]
// one (discard_doesnt_unborrow) in cell.panic.cpp. cell_set and cell_replace
// are translated for their integer halves: std2::cell holds only trivially
// copyable types, so the String halves have no counterpart. refcell_borrow
// and refcell_borrow_mut run in a const block in the original and at run
// time here. Not translated:
//   - std2 has no such function: unsafe_cell get_mut / into_inner / raw_get
//     (smoketest_unsafe_cell, unsafe_cell_raw_get), == on cells
//     (smoketest_cell), Cell::update, as_ptr, default construction
//     (cell_default, refcell_default), Cell::into_inner, Ref::map and
//     map_split (6), RefCell::replace and swap (refcell_replace,
//     refcell_swap and the two should_panic tests refcell_swap_borrows,
//     refcell_replace_borrows), formatting (3).
//   - a cell of a type with a user-written copy: cell_does_not_clone.
//   - unsized contents and coercions: unsafe_cell_unsized, refcell_unsized,
//     refcell_ref_coercion.
//   - const evaluation only: const_cells.
//   - ref_clone_updates_flag: copying a ref_cell::ref does not compile in
//     std2 (a std2 bug, reported).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void double_imm_borrow() safe {
  std2::ref_cell<int> x(0);
  auto _b1 = x.borrow();
  x.borrow();
}

void no_mut_then_imm_borrow() safe {
  std2::ref_cell<int> x(0);
  auto _b1 = x.borrow_mut();
  CHECK(x.try_borrow().is_none());
}

void no_imm_then_borrow_mut() safe {
  std2::ref_cell<int> x(0);
  auto _b1 = x.borrow();
  CHECK(x.try_borrow_mut().is_none());
}

void no_double_borrow_mut() safe {
  std2::ref_cell<int> x(0);
  CHECK(x.try_borrow().is_some());
  auto _b1 = x.borrow_mut();
  CHECK(x.try_borrow().is_none());
}

void imm_release_borrow_mut() safe {
  std2::ref_cell<int> x(0);
  {
    auto _b1 = x.borrow();
  }
  x.borrow_mut();
}

void mut_release_borrow_mut() safe {
  std2::ref_cell<int> x(0);
  {
    auto _b1 = x.borrow_mut();
  }
  x.borrow();
}

void double_borrow_single_release_no_borrow_mut() safe {
  std2::ref_cell<int> x(0);
  auto _b1 = x.borrow();
  {
    auto _b2 = x.borrow();
  }
  CHECK(x.try_borrow().is_some());
  CHECK(x.try_borrow_mut().is_none());
}

void cell_set() safe {
  std2::cell<int> cell(10);
  cell.set(20);
  CHECK_EQ(20, cell.get());
}

void cell_replace() safe {
  std2::cell<int> cell(10);
  CHECK_EQ(10, cell.replace(20));
  CHECK_EQ(20, cell.get());
}

struct Point {
  long x;
  long y;
  long z;
};

void f(const std2::cell<Point>^ p) safe {
  CHECK_EQ(p.get().z, 12);
  p.set(Point{10, 11, 13});
  CHECK_EQ(p.get().z, 13);
}

void cell_exterior() safe {
  Point a{10, 11, 12};
  std2::cell<Point> b(a);
  CHECK_EQ(b.get().z, 12);
  f(^const b);
  CHECK_EQ(a.z, 12);
  CHECK_EQ(b.get().z, 13);
}

void refcell_borrow() safe {
  std2::ref_cell<int> a(0);
  CHECK(a.try_borrow().is_some());
  CHECK(a.try_borrow_mut().is_some());
  auto a_ref = a.borrow();
  CHECK(*a_ref == 0);
  CHECK(a.try_borrow().is_some());
  CHECK(a.try_borrow_mut().is_none());
}

void refcell_borrow_mut() safe {
  std2::ref_cell<int> a(0);
  {
    CHECK(a.try_borrow().is_some());
    CHECK(a.try_borrow_mut().is_some());
    auto a_ref = a.borrow_mut();
    CHECK(*a_ref == 0);
    *mut a_ref = 10;
    CHECK(*a_ref == 10);
    CHECK(a.try_borrow().is_none());
    CHECK(a.try_borrow_mut().is_none());
  }
  CHECK(*mut a.get_mut() == 10);
}

int main() safe {
  double_imm_borrow();
  no_mut_then_imm_borrow();
  no_imm_then_borrow_mut();
  no_double_borrow_mut();
  imm_release_borrow_mut();
  mut_release_borrow_mut();
  double_borrow_single_release_no_borrow_mut();
  cell_set();
  cell_replace();
  cell_exterior();
  refcell_borrow();
  refcell_borrow_mut();
  return 0;
}
