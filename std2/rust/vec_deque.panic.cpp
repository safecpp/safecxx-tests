// Translated from rust-lang/rust library/alloctests/tests/vec_deque.rs at
// commit 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// The one #[should_panic] test that std2 can express. The list of what is
// not translated is in vec_deque.pass.cpp.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t 2>&1 | FileCheck %s
// CHECK: deque subscript is out-of-bounds

#feature on safety
#include <std2.h>

int test_index_out_of_bounds() safe {
  std2::deque<int> deq{};
  for (int i = 1; i < 4; ++i) {
    mut deq.push_front(i);
  }
  return deq[3];
}

int main() safe {
  return test_index_out_of_bounds();
}
