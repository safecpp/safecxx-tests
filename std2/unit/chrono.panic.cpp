// std2::chrono::duration arithmetic that leaves the 64-bit range panics, in
// each operation and in each direction, as does division by zero. Unit
// functions and time_point arithmetic go through the same operations.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t add 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t add-negative 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t sub 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t sub-negative 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t mul 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t mul-negative 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t div-minus-one 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t seconds 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t hours 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t point-plus 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t point-minus 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t point-difference 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t div-zero 2>&1 | FileCheck %s --check-prefix=ZERO
// RUN: %t none
// OVERFLOW: chrono duration arithmetic overflowed
// ZERO: chrono duration divided by zero

#include <cstdint>
#include <cstring>

#feature on safety
#include <std2.h>

namespace chrono = std2::chrono;

struct test_clock { };

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  const std::int64_t max64 = 0x7fffffffffffffffLL;
  chrono::duration most = chrono::nanoseconds(max64);
  chrono::duration least = chrono::nanoseconds(-max64 - 1);
  chrono::duration one = chrono::nanoseconds(1);
  chrono::time_point<test_clock> late(most);
  chrono::time_point<test_clock> early(least);
  chrono::duration r{};
  unsafe {
    if (!std::strcmp(mode, "add")) r = most + one;
    if (!std::strcmp(mode, "add-negative")) r = least + chrono::nanoseconds(-1);
    if (!std::strcmp(mode, "sub")) r = least - one;
    if (!std::strcmp(mode, "sub-negative")) r = most - chrono::nanoseconds(-1);
    if (!std::strcmp(mode, "mul")) r = most * 2;
    if (!std::strcmp(mode, "mul-negative")) r = least * -1;
    if (!std::strcmp(mode, "div-minus-one")) r = least / -1;
    if (!std::strcmp(mode, "seconds")) r = chrono::seconds(max64 / 1000);
    if (!std::strcmp(mode, "hours")) r = chrono::hours(3000000);
    if (!std::strcmp(mode, "point-plus")) r = (late + one).time_since_epoch();
    if (!std::strcmp(mode, "point-minus")) r = (early - one).time_since_epoch();
    if (!std::strcmp(mode, "point-difference")) r = late - early;
    if (!std::strcmp(mode, "div-zero")) r = one / 0;
  }
  return r.count() == 0 ? 0 : 1;
}
