// Runs the Safe C++ runtime checks. With no argument every check passes;
// with one, the program makes the named check fail, which writes the panic
// message to stderr and aborts.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: not --crash %t.exe array 2>&1 | FileCheck %s --check-prefix=ARRAY
// RUN: not --crash %t.exe negative 2>&1 | FileCheck %s --check-prefix=NEGATIVE
// RUN: not --crash %t.exe safe-array 2>&1 | FileCheck %s --check-prefix=SAFE-ARRAY
// RUN: not --crash %t.exe slice 2>&1 | FileCheck %s --check-prefix=SLICE
// RUN: not --crash %t.exe zero 2>&1 | FileCheck %s --check-prefix=ZERO
// RUN: not --crash %t.exe overflow 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t.exe remainder 2>&1 | FileCheck %s --check-prefix=REMAINDER
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: not --crash %t.opt.exe slice 2>&1 | FileCheck %s --check-prefix=SLICE
// RUN: not --crash %t.opt.exe zero 2>&1 | FileCheck %s --check-prefix=ZERO
// An unchecked subscript in range.
// RUN: %t.exe unchecked

#feature on safety

using size_t = decltype(sizeof 0);
extern "C" void abort();
extern "C" int strcmp(const char*, const char*);
static void check(bool OK) {
  if (!OK)
    abort();
}

// ARRAY: panic-run.cpp:[[@LINE+3]]:{{[0-9]+}}
// ARRAY-NEXT: {{^}}int legacy(size_t){{$}}
// ARRAY-NEXT: {{^}}subscript is out-of-range of type int[4]{{$}}
int legacy(size_t i) { int a[4] {1, 2, 3, 4}; return a[i]; }

// NEGATIVE: panic-run.cpp:[[@LINE+3]]:{{[0-9]+}}
// NEGATIVE-NEXT: {{^}}int negative(int) safe{{$}}
// NEGATIVE-NEXT: {{^}}subscript is out-of-range of type int[4]{{$}}
int negative(int i) safe { int a[4] {1, 2, 3, 4}; return a[i]; }

// SAFE-ARRAY: panic-run.cpp:[[@LINE+3]]:{{[0-9]+}}
// SAFE-ARRAY-NEXT: {{^}}int safe_array([int; 3], size_t) safe{{$}}
// SAFE-ARRAY-NEXT: {{^}}subscript is out-of-range of type [int; 3]{{$}}
int safe_array([int; 3] a, size_t i) safe { return a[i]; }

// SLICE: panic-run.cpp:[[@LINE+3]]:{{[0-9]+}}
// SLICE-NEXT: {{^}}int slice(const [int; dyn] ^, size_t) safe{{$}}
// SLICE-NEXT: {{^}}subscript is out-of-range of type const [int; dyn]{{$}}
int slice(const [int; dyn]^ s, size_t i) safe { return s[i]; }

// ZERO: panic-run.cpp:[[@LINE+6]]:{{[0-9]+}}
// ZERO-NEXT: {{^}}int divide(int, int) safe{{$}}
// ZERO-NEXT: {{^}}cannot divide integer type int by 0{{$}}
// OVERFLOW: panic-run.cpp:[[@LINE+3]]:{{[0-9]+}}
// OVERFLOW-NEXT: {{^}}int divide(int, int) safe{{$}}
// OVERFLOW-NEXT: {{^}}cannot divide int -2147483648 by -1{{$}}
int divide(int a, int b) safe { return a / b; }

// REMAINDER: panic-run.cpp:[[@LINE+3]]:{{[0-9]+}}
// REMAINDER-NEXT: {{^}}long remainder(long, long) safe{{$}}
// REMAINDER-NEXT: {{^}}cannot divide integer type long by 0{{$}}
long remainder(long a, long b) safe { return a % b; }

int unchecked([int; 4] a, size_t i) safe { return a[i; unsafe]; }

int main(int argc, char** argv) {
  int carr[4] {1, 2, 3, 4};
  [int; 3] sarr {10, 20, 30};
  // Values the optimizer can't see, so the checks run at runtime.
  int zero = argc > 2 ? 1 : 0;
  int minus_one = zero - 1;
  int int_min = -2147483647 + minus_one;
  size_t four = (size_t)argc + 3 - (argc > 1);

  if (argc < 2) {
    check(legacy(3) == 4);
    check(negative(0) == 1);
    check(safe_array(sarr, 2) == 30);
    check(slice(^carr, 3) == 4);
    check(slice(^sarr, 2) == 30);
    check(divide(7, 2) == 3 && divide(int_min, 1) == int_min);
    check(remainder(7, 3) == 1);
    return 0;
  }
  const char* mode = argv[1];
  if (!strcmp(mode, "array"))
    return legacy(four);
  if (!strcmp(mode, "negative"))
    return negative(minus_one);
  if (!strcmp(mode, "safe-array"))
    return safe_array(sarr, four - 1);
  if (!strcmp(mode, "slice"))
    return slice(^carr, four);
  if (!strcmp(mode, "zero"))
    return divide(1, zero);
  if (!strcmp(mode, "overflow"))
    return divide(int_min, minus_one);
  if (!strcmp(mode, "remainder"))
    return (int)remainder(1, zero);
  if (!strcmp(mode, "unchecked")) {
    [int; 4] a {1, 2, 3, 4};
    return unchecked(a, 3) == 4 ? 0 : 1;
  }
  return 1;
}
