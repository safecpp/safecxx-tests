// Translated from rust-lang/rust library/alloctests/tests/rc.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 12 of the file's 65 tests are translated. Not translated:
//   - std2::rc has no such function: try_unwrap, into_inner, into_raw /
//     from_raw (4 tests), make_mut (4 test_cowrc_* tests and the allocator
//     issue test), ptr_eq, Weak::new (uninhabited, test_new_weak), counts
//     read through a weak reference (weak_counts), new_cyclic (3),
//     UniqueRc (6), ==  and != on rc (float_nan_ne, partial_eq, eq),
//     formatting (test_show), new_uninit_slice.
//   - unsized or dyn contents and conversions from other containers: slice,
//     trait_object, eq_unsized, eq_unsized_slice, shared_from_iter_* (4),
//     test_unsized, test_maybe_thin_unsized, test_from_str,
//     test_copy_from_slice, test_clone_from_slice (2), test_from_box_* (5),
//     test_from_vec, test_downcast, test_array_from_slice.
//   - unwinding: panic_no_leak.
//   - a property of Rust's drop checker with no std2 counterpart:
//     weak_may_dangle.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void test_clone() safe {
  std2::rc<std2::ref_cell<int>> x(std2::ref_cell<int>(5));
  std2::rc<std2::ref_cell<int>> y = cpy x;
  {
    auto m = x->borrow_mut();
    *mut m = 20;
  }
  CHECK_EQ(*y->borrow(), 20);
}

void test_simple() safe {
  std2::rc<int> x(5);
  CHECK_EQ(*x, 5);
}

void test_simple_clone() safe {
  std2::rc<int> x(5);
  std2::rc<int> y = cpy x;
  CHECK_EQ(*x, 5);
  CHECK_EQ(*y, 5);
}

void test_destructor() safe {
  std2::rc<std2::box<int>> x(std2::box<int>(5));
  CHECK_EQ(**x, 5);
}

void test_live() safe {
  std2::rc<int> x(5);
  auto y = x.downgrade();
  CHECK(y.upgrade().is_some());
}

void test_dead() safe {
  std2::rc<int> x(5);
  auto y = x.downgrade();
  drp x;
  CHECK(y.upgrade().is_none());
}

struct Cycle {
  std2::ref_cell<std2::optional<std2::rc<Cycle>::weak>> x;
};

void weak_self_cyclic() safe {
  std2::rc<Cycle> a(Cycle{std2::ref_cell<std2::optional<std2::rc<Cycle>::weak>>(.none)});
  std2::rc<Cycle>::weak b = (cpy a).downgrade();
  {
    auto m = a->x.borrow_mut();
    *mut m = .some(rel b);
  }
  // hopefully we don't double-free (or leak)...
}

template<class T>
bool is_unique_helper(const std2::rc<T>^ self) safe {
  return self.weak_count() == 0 && self.strong_count() == 1;
}

void is_unique() safe {
  std2::rc<int> x(3);
  CHECK(is_unique_helper(^const x));
  std2::rc<int> y = cpy x;
  CHECK(!is_unique_helper(^const x));
  drp y;
  CHECK(is_unique_helper(^const x));
  auto w = x.downgrade();
  CHECK(!is_unique_helper(^const x));
  drp w;
  CHECK(is_unique_helper(^const x));
}

void test_strong_count() safe {
  std2::rc<int> a(0);
  CHECK(a.strong_count() == 1);
  auto w = a.downgrade();
  CHECK(a.strong_count() == 1);
  std2::rc<int> b = w.upgrade().expect("upgrade of live rc failed");
  CHECK(b.strong_count() == 2);
  CHECK(a.strong_count() == 2);
  drp w;
  drp a;
  CHECK(b.strong_count() == 1);
  std2::rc<int> c = cpy b;
  CHECK(b.strong_count() == 2);
  CHECK(c.strong_count() == 2);
}

void test_weak_count() safe {
  std2::rc<int> a(0);
  CHECK(a.strong_count() == 1);
  CHECK(a.weak_count() == 0);
  auto w = a.downgrade();
  CHECK(a.strong_count() == 1);
  CHECK(a.weak_count() == 1);
  drp w;
  CHECK(a.strong_count() == 1);
  CHECK(a.weak_count() == 0);
  std2::rc<int> c = cpy a;
  CHECK(a.strong_count() == 2);
  CHECK(a.weak_count() == 0);
  drp c;
}

bool has_mut(std2::rc<int>^ x) safe {
  return x.get_mut().is_some();
}

void get_mut() safe {
  std2::rc<int> x(3);
  *mut x.get_mut().or_panic() = 4;
  CHECK_EQ(*x, 4);
  std2::rc<int> y = cpy x;
  CHECK(!has_mut(^x));
  drp y;
  CHECK(has_mut(^x));
  auto _w = x.downgrade();
  CHECK(!has_mut(^x));
}

void test_from_owned() safe {
  int foo = 123;
  std2::rc<int> foo_rc(foo);
  CHECK(123 == *foo_rc);
}

int main() safe {
  test_clone();
  test_simple();
  test_simple_clone();
  test_destructor();
  test_live();
  test_dead();
  weak_self_cyclic();
  is_unique();
  test_strong_count();
  test_weak_count();
  get_mut();
  test_from_owned();
  return 0;
}
