// Translated from rust-lang/rust
// library/alloctests/tests/collections/binary_heap.rs at commit 7814736. The
// original is licensed under MIT or Apache-2.0; this translation is under
// the same terms.
//
// test_empty_peek. In Rust, peek on an empty heap is None; std2's top, as
// std::priority_queue's would be if it were checked, has no value to give
// and panics. See binary_heap.pass.cpp for the rest of the file.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t 2>&1 | FileCheck %s

// CHECK: front of an empty vector

#feature on safety
#include <std2.h>

int test_empty_peek() safe {
  std2::priority_queue<int> empty { };
  return *empty.top();
}

int main() safe {
  return test_empty_peek();
}
