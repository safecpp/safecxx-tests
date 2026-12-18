// std2::subslice, Rust's &s[begin..end]: a borrow of part of a slice, with
// the slice's lifetime, that panics on a range outside it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t reversed 2>&1 | FileCheck %s --check-prefix=PANIC
// RUN: not --crash %t past-end 2>&1 | FileCheck %s --check-prefix=PANIC
// RUN: not %safecxx -std=c++20 -fsyntax-only -DBORROW_ERROR %s 2>&1 | FileCheck %s --check-prefix=BORROW

#feature on safety
#include <std2.h>

int sum(const [int; dyn]^ s) safe {
  int total = 0;
  for (std::size_t i = 0; i < (*s)~length; ++i) total += s[i];
  return total;
}

void bump([int; dyn]^ s) safe {
  for (std::size_t i = 0; i < (*s)~length; ++i) s[i] += 100;
}

int main(int argc, char** argv) safe {
  [int; 5] a { 1, 2, 3, 4, 5 };
  const [int; dyn]^ all = a;
  const [int; dyn]^ mid = std2::subslice(all, 1, 4);
  const [int; dyn]^ none = std2::subslice(all, 5, 5);
  unsafe { printf("%d %d %zu\n", sum(mid), sum(none), (*mid)~length); }
  // CHECK: 9 0 3

  [int; dyn]^ whole = ^a;
  bump(std2::subslice(whole, 3, 5));
  unsafe { printf("%d %d %d\n", a[2], a[3], a[4]); }
  // CHECK: 3 104 105

#ifdef BORROW_ERROR
  [int; dyn]^ all_mut = ^a;
  [int; dyn]^ tail = std2::subslice(all_mut, 2, 5);
  a[0] = 0;
  // BORROW: error: cannot write to {{.*}} while it is mutably borrowed
  bump(tail);
#endif

  if (argc > 1) {
    std::size_t begin = 3, end = 2;
    unsafe {
      if (0 == strcmp(argv[1], "past-end")) { begin = 4; end = 6; }
    }
    // PANIC: subslice out of range
    [int; dyn]^ again = ^a;
    (void)std2::subslice(again, begin, end);
  }
  return 0;
}
