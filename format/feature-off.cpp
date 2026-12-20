// The dialect's layout applies from `#feature on safety` to
// `#feature off safety`; before and after it, `^` and `/` are operators.
// REQUIRES: clang-format
// RUN: %clang_format --style=LLVM %s | FileCheck %s

int before(int a, int b) { return a^b/c; }
// CHECK: int before(int a, int b) { return a ^ b / c; }

#feature on safety
int^ inside(int^ p) safe { return p; }
// CHECK: int^ inside(int^ p) safe { return p; }
void tail(T/a x, int y) safe;
// CHECK: void tail(T/a x, int y) safe;

#feature off safety
int after(int a, int b) { return a^b/c; }
// CHECK: int after(int a, int b) { return a ^ b / c; }
void pointer(int^ p);
// CHECK: void pointer(int ^ p);
