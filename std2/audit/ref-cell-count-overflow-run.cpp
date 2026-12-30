// A ref_cell's count of shared guards must not overflow. Forgetting copies
// of a guard leaks counts; after 2^31 of them the count must panic rather
// than wrap, because a wrapped (negative) count lets try_borrow_mut succeed
// while a shared guard is still alive. The count is a signed int, so an
// increment past INT_MAX would be undefined behaviour, which an optimized
// build may turn into anything; the test is built with the overflow check
// of UndefinedBehaviorSanitizer, which would stop at it. See
// UNSAFE_AUDIT.md, B8.
// REQUIRES: safecxx, ubsan
// RUN: %safecxx -std=c++20 -O1 -fsanitize=signed-integer-overflow -fno-sanitize-recover=all %s -lstdc++ -o %t
// RUN: not --crash %t > %t.out 2>&1
// RUN: FileCheck %s < %t.out
// CHECK: start
// CHECK: ref_cell shared borrow count overflowed
// CHECK-NOT: runtime error
// CHECK-NOT: aliased

#include <cstdio>

#feature on safety
#include <std2.h>

int main() safe {
  unsafe { printf("start\n"); fflush(stdout); }
  std2::ref_cell<int> c(1);
  auto r = c.borrow();
  // r holds one count; INT_MAX more take it past INT_MAX.
  for (long i = 0; i < 2147483647L; ++i)
    std2::forget(cpy r);
  auto m = c.try_borrow_mut();
  if (m.is_some()) {
    unsafe { printf("aliased\n"); fflush(stdout); }
  }
  return 0;
}
