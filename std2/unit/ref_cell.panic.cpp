// std2::ref_cell's borrow and borrow_mut panic when the guard they ask for
// would break the rule of one writer or many readers, in each combination.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t shared-then-mut 2>&1 | FileCheck %s --check-prefix=MUT
// RUN: not --crash %t two-shared-then-mut 2>&1 | FileCheck %s --check-prefix=MUT
// RUN: not --crash %t mut-then-shared 2>&1 | FileCheck %s --check-prefix=SHARED
// RUN: not --crash %t mut-then-mut 2>&1 | FileCheck %s --check-prefix=MUT
// RUN: not --crash %t try-mut-then-shared 2>&1 | FileCheck %s --check-prefix=SHARED
// RUN: %t none
// The message names the kind of borrow that was refused.
// MUT: ref_cell failed to acquire mutable borrow
// SHARED: ref_cell failed to acquire const borrow

#include <cstring>

#feature on safety
#include <std2.h>

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe { bool shared_then_mut = !std::strcmp(mode, "shared-then-mut"); }
  unsafe { bool two_shared_then_mut = !std::strcmp(mode, "two-shared-then-mut"); }
  unsafe { bool mut_then_shared = !std::strcmp(mode, "mut-then-shared"); }
  unsafe { bool mut_then_mut = !std::strcmp(mode, "mut-then-mut"); }
  unsafe { bool try_mut_then_shared = !std::strcmp(mode, "try-mut-then-shared"); }

  std2::ref_cell<int> c(1);
  if (shared_then_mut) {
    auto r = c.borrow();
    auto m = c.borrow_mut();
  }
  if (two_shared_then_mut) {
    auto r1 = c.borrow();
    auto r2 = c.borrow();
    drp r1;
    auto m = c.borrow_mut();
  }
  if (mut_then_shared) {
    auto m = c.borrow_mut();
    auto r = c.borrow();
  }
  if (mut_then_mut) {
    auto m1 = c.borrow_mut();
    auto m2 = c.borrow_mut();
  }
  if (try_mut_then_shared) {
    auto m = c.try_borrow_mut();
    auto r = c.borrow();
  }
  // With no guard alive, both kinds are available again.
  {
    auto m = c.borrow_mut();
    *mut m = 2;
  }
  auto r = c.borrow();
  return *r == 2 ? 0 : 1;
}
