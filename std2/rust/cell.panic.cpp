// Translated from rust-lang/rust library/coretests/tests/cell.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// The #[should_panic] test of that file that std2 can express; the others
// (refcell_swap_borrows, refcell_replace_borrows) need RefCell::swap and
// replace. See cell.pass.cpp for the rest of the file.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t 2>&1 | FileCheck %s
// CHECK: ref_cell failed to acquire

#feature on safety
#include <std2.h>

void discard_doesnt_unborrow() safe {
  std2::ref_cell<int> x(0);
  auto _b = x.borrow();
  // `let _ = _b;` in the original does not move the guard.
  auto _b2 = x.borrow_mut();
}

int main() safe {
  discard_doesnt_unborrow();
  return 0;
}
