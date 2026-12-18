// C migration fixture, stage 2: the program as Safe C++. Every function is
// safe and there is no unsafe block in the ported code (the printf calls in
// this driver are the only ones). It prints what the C program prints, and
// the out-of-bounds read that C performed silently panics.
// The pointers were classified by hand today; a stage-2 tool has to propose
// the classification in ../Inputs/intbuf-safe.h from Inputs/intbuf-stage1.cpp.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s --check-prefix=OUT
// RUN: not --crash %t overflow 2>&1 | FileCheck %s --check-prefix=OVERFLOW

#include <cstring>

#include "Inputs/intbuf-safe.h"

// The feature is per file: the header turned it on for itself only.
#feature on safety

// OUT: sum 29
// OUT-NEXT: max 9
// OUT-NEXT: range 1 9
// OUT-NEXT: even 1
// OUT-NEXT: sorted 9 7 5 4 3 1

int main(int argc, char** argv) safe {
  intbuf b{};
  int values[] = {5, 3, 9, 1, 7, 4};
  for (std::size_t i = 0; i < 6; ++i)
    intbuf_push(^b, values[i]);

  unsafe { printf("sum %ld\n", sum(b.data.slice())); }

  int max = match(intbuf_max(^b)) -> int { .some(m) => *m; .none => -1; };
  unsafe { printf("max %d\n", max); }

  int lo = 0;
  int hi = 0;
  if (intbuf_range(b, ^lo, ^hi))
    unsafe { printf("range %d %d\n", lo, hi); }

  int even = 0;
  intbuf_each(b, count_even, ^even);
  unsafe { printf("even %d\n", even); }

  intbuf_sort(^b, order::descending);
  unsafe { printf("sorted"); }
  for (std::size_t i = 0; i < b.data.size(); ++i)
    unsafe { printf(" %d", b.data[i]); }
  unsafe { printf("\n"); }

  // C: sum(b->data, b->len + 1000). A slice carries its length, so the only
  // way to ask for more is to cut a longer slice, and that is checked.
  unsafe { bool overflow = argc > 1 && std::strcmp(argv[1], "overflow") == 0; }
  if (overflow) {
    // OVERFLOW: subslice out of range
    long total = sum(std2::subslice(b.data.slice(), 0, b.data.size() + 1000));
    unsafe { printf("overflow %ld\n", total); }
  }
  return 0;
}
