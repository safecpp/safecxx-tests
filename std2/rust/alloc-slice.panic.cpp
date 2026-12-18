// Translated from rust-lang/rust library/alloctests/tests/slice.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// The #[should_panic] tests of slice.rs that map to std2: 4 of its 16. The
// others are of swap_remove, windows, the chunks family and the vec! macro.
// The two copy_from_slice tests expect Rust's message, which names both
// lengths; std2::copy panics with its own. See alloc-slice.pass.cpp for the
// rest of the file.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t test_insert_oob 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t test_remove_fail 2>&1 | FileCheck %s --check-prefix=REMOVE
// RUN: not --crash %t test_copy_from_slice_dst_longer 2>&1 | FileCheck %s --check-prefix=COPY
// RUN: not --crash %t test_copy_from_slice_dst_shorter 2>&1 | FileCheck %s --check-prefix=COPY
// RUN: %t none

// INSERT: vector insert index is out-of-bounds
// REMOVE: vector remove index is out-of-bounds
// COPY: copy between slices of different lengths

#include <cstring>

#feature on safety
#include <std2.h>

void test_insert_oob() safe {
  std2::vector<int> a { 1, 2, 3 };
  mut a.insert(4, 5);
}

void test_remove_fail() safe {
  std2::vector<int> a { 1 };
  mut a.remove(0);
  mut a.remove(0);
}

void test_copy_from_slice_dst_longer() safe {
  std2::vector<int> src { 0, 1, 2, 3 };
  std2::vector<int> dst { 0, 0, 0, 0, 0 };
  std2::copy(src.slice(), mut dst.slice());
}

void test_copy_from_slice_dst_shorter() safe {
  std2::vector<int> src { 0, 1, 2, 3 };
  std2::vector<int> dst { 0, 0, 0 };
  std2::copy(src.slice(), mut dst.slice());
}

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return std::strcmp(mode, name) == 0; };
  if (is("test_insert_oob")) test_insert_oob();
  if (is("test_remove_fail")) test_remove_fail();
  if (is("test_copy_from_slice_dst_longer")) test_copy_from_slice_dst_longer();
  if (is("test_copy_from_slice_dst_shorter")) test_copy_from_slice_dst_shorter();
  return 0;
}
