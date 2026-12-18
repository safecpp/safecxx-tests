// Translated from rust-lang/rust library/alloctests/tests/vec.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// The #[should_panic] tests of vec.rs that map to std2: 9 of its 24. The
// others are of drain, splice, extract_if, swap_remove, extend_from_within
// and into_flattened, which std2::vector doesn't have. See vec.pass.cpp for
// the rest of the file.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t test_vec_truncate_fail 2>&1 | FileCheck %s --check-prefix=BADELEM
// RUN: not --crash %t test_index_out_of_bounds 2>&1 | FileCheck %s --check-prefix=SUBSCRIPT
// RUN: not --crash %t test_slice_out_of_bounds_1 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t test_slice_out_of_bounds_2 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t test_slice_out_of_bounds_3 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t test_slice_out_of_bounds_4 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t test_slice_out_of_bounds_5 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t max_insert 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t max_remove 2>&1 | FileCheck %s --check-prefix=REMOVE
// RUN: %t none

// BADELEM: BadElem panic: 0xbadbeef
// SUBSCRIPT: vector subscript is out-of-bounds
// SUBSLICE: subslice out of range
// INSERT: vector insert index is out-of-bounds
// REMOVE: vector remove index is out-of-bounds

#include <cstring>

#feature on safety
#include <std2.h>

struct BadElem {
  int value;
  explicit BadElem(int v) safe : value(v) { }
  ~BadElem() safe {
    if (value == 0xbadbeef) std2::panic("BadElem panic: 0xbadbeef");
  }
};

void test_vec_truncate_fail() safe {
  std2::vector<BadElem> v { BadElem(1), BadElem(2), BadElem(0xbadbeef), BadElem(4) };
  mut v.truncate(0);
}

void test_index_out_of_bounds() safe {
  std2::vector<int> vec { 1, 2, 3 };
  int unused = vec[3];
}

const std::size_t MAX = static_cast<std::size_t>(-1);

// &x[!0..]
void test_slice_out_of_bounds_1() safe {
  std2::vector<int> x { 1, 2, 3, 4, 5 };
  auto unused = std2::subslice(x.slice(), MAX, x.size());
}

// &x[..6]
void test_slice_out_of_bounds_2() safe {
  std2::vector<int> x { 1, 2, 3, 4, 5 };
  auto unused = std2::subslice(x.slice(), 0, 6);
}

// &x[!0..4]
void test_slice_out_of_bounds_3() safe {
  std2::vector<int> x { 1, 2, 3, 4, 5 };
  auto unused = std2::subslice(x.slice(), MAX, 4);
}

// &x[1..6]
void test_slice_out_of_bounds_4() safe {
  std2::vector<int> x { 1, 2, 3, 4, 5 };
  auto unused = std2::subslice(x.slice(), 1, 6);
}

// &x[3..2]
void test_slice_out_of_bounds_5() safe {
  std2::vector<int> x { 1, 2, 3, 4, 5 };
  auto unused = std2::subslice(x.slice(), 3, 2);
}

void max_insert() safe {
  std2::vector<int> v { 0 };
  mut v.insert(MAX, 1);
}

void max_remove() safe {
  std2::vector<int> v { 0 };
  mut v.remove(MAX);
}

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return std::strcmp(mode, name) == 0; };
  if (is("test_vec_truncate_fail")) test_vec_truncate_fail();
  if (is("test_index_out_of_bounds")) test_index_out_of_bounds();
  if (is("test_slice_out_of_bounds_1")) test_slice_out_of_bounds_1();
  if (is("test_slice_out_of_bounds_2")) test_slice_out_of_bounds_2();
  if (is("test_slice_out_of_bounds_3")) test_slice_out_of_bounds_3();
  if (is("test_slice_out_of_bounds_4")) test_slice_out_of_bounds_4();
  if (is("test_slice_out_of_bounds_5")) test_slice_out_of_bounds_5();
  if (is("max_insert")) max_insert();
  if (is("max_remove")) max_remove();
  return 0;
}
