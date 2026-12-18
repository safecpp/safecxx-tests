// Translated from rust-lang/rust
// library/alloc/src/collections/btree/set/tests.rs at commit 7814736. The
// original is licensed under MIT or Apache-2.0; this translation is under
// the same terms.
//
// 3 of the file's 33 tests are translated. Not translated:
//   - std2::set has no such function (set relations and operations, first /
//     last, pop_first / pop_last, append, split_off, extend, formatting,
//     from an array, replace / get / take): test_intersection,
//     test_difference, test_symmetric_difference, test_union,
//     test_is_disjoint, test_is_subset, test_is_superset, test_show,
//     test_extend_ref, test_recovery, test_ord_absence, test_append,
//     test_first_last, test_split_off_empty_right,
//     test_split_off_empty_left, test_split_off_large_random_sorted,
//     from_array
//   - ranges: test_range_panic_1, test_range_panic_2
//   - iterators and iterator adaptors, retain, extract_if:
//     test_iter_min_max, the four *_size_hint tests, test_retain,
//     test_extract_if, test_zip, test_from_iter
//   - unwinding: test_extract_if_drop_panic_leak,
//     test_extract_if_pred_panic_leak
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void test_clone_eq() safe {
  std2::set<int> m{};

  mut m.insert(1);
  mut m.insert(2);

  CHECK(cpy m == m);
}

void test_clear() safe {
  std2::set<int> x{};
  mut x.insert(1);

  mut x.clear();
  CHECK(x.empty());
}

void test_remove() safe {
  std2::set<int> x{};
  CHECK(x.empty());

  mut x.insert(1);
  mut x.insert(2);
  mut x.insert(3);
  mut x.insert(4);

  int zero = 0;
  int one = 1;
  int two = 2;
  int three = 3;
  int four = 4;
  int five = 5;
  CHECK_EQ(mut x.remove(two), true);
  CHECK_EQ(mut x.remove(zero), false);
  CHECK_EQ(mut x.remove(five), false);
  CHECK_EQ(mut x.remove(one), true);
  CHECK_EQ(mut x.remove(two), false);
  CHECK_EQ(mut x.remove(three), true);
  CHECK_EQ(mut x.remove(four), true);
  CHECK_EQ(mut x.remove(four), false);
  CHECK(x.empty());
}

int main() safe {
  test_clone_eq();
  test_clear();
  test_remove();
  return 0;
}
