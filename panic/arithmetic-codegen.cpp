// The code for arithmetic that ordinary C++ leaves undefined: before
// '#feature on safety' it is what Clang always emits, with nsw, unmasked
// shift counts and fptosi; after it none of these is left, in safe functions
// and in others, also in a template and read back from a precompiled header.
// In a constant expression overflow is still an error.
// REQUIRES: safecxx, split-file
// RUN: split-file %s %t
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -fno-discard-value-names -o - %t/a.cpp | FileCheck %t/a.h
// RUN: %safecxx -std=c++20 -fno-exceptions -xc++-header %t/a.h -o %t/a.h.pch
// RUN: %safecxx -std=c++20 -fno-exceptions -include-pch %t/a.h.pch -S -emit-llvm -fno-discard-value-names -o - %t/use.cpp | FileCheck %t/a.h
// RUN: %safecxx -std=c++20 -fno-exceptions -ftrapv -S -emit-llvm -fno-discard-value-names -o - %t/a.cpp | FileCheck %t/a.cpp --check-prefix=TRAPV
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %t/constant.cpp

//--- a.h
// CHECK-LABEL: define {{.*}} @before(
// CHECK: add nsw i32
// CHECK: shl i32 %{{[0-9]+}}, %{{[0-9]+}}
// CHECK: fptosi double
extern "C" inline int before(int a, int n, double d) {
  int s = a + n;
  int t = a << n;
  return s ^ t ^ int(d);
}

#feature on safety

// CHECK-LABEL: define {{.*}} @plain(
// CHECK-NOT: nsw
// CHECK-NOT: fptosi double
// CHECK: add i32
// CHECK-NOT: nsw
// CHECK: sub i32
// CHECK-NOT: nsw
// CHECK: mul i32
// CHECK-NOT: nsw
// CHECK: add i32 %{{.*}}, 1
// CHECK-NOT: nsw
// CHECK: sub i32 0,
extern "C" inline int plain(int a, int b) {
  int r = (a + b) ^ (a - b) ^ (a * b);
  ++a;
  return r ^ a ^ -b;
}

// CHECK-LABEL: define {{.*}} @shifts(
// CHECK: %sh.mask = and i32 %{{.*}}, 31
// CHECK-NEXT: shl i32 %{{.*}}, %sh.mask
// CHECK: %sh.mask{{.*}} = and i32 %{{.*}}, 31
// CHECK-NEXT: ashr i32
// A constant count in range needs no mask.
// CHECK-NOT: and i32
// CHECK: shl i32 %{{.*}}, 3
extern "C" inline int shifts(int a, int n) safe {
  int r = a << n;
  a >>= n;
  return r ^ a ^ (a << 3);
}

// CHECK-LABEL: define {{.*}} @conversions(
// CHECK: call i8 @llvm.fptoui.sat.i8.f64(
// CHECK: call i32 @llvm.fptosi.sat.i32.f64(
// CHECK: call i32 @llvm.fptosi.sat.i32.f64(
extern "C" inline int conversions(double d, int a) safe {
  unsigned char implicit = d;
  a += d;
  return static_cast<int>(d) ^ implicit ^ a;
}

// CHECK-LABEL: define {{.*}} @_Z7genericIiET_S0_S0_(
// CHECK-NOT: nsw
// CHECK: add i32
template<class T>
T generic(T a, T b) safe { return a + b; }

//--- a.cpp
#include "a.h"
#include "use.cpp"
// -ftrapv decides what overflow does.
// TRAPV-LABEL: define {{.*}} @plain(
// TRAPV: llvm.sadd.with.overflow.i32

//--- use.cpp
int use(int a, int b, double d) {
  return before(a, b, d) + plain(a, b) + shifts(a, b) + conversions(d, a) +
         generic(a, b);
}

//--- constant.cpp
#feature on safety
constexpr int add(int a, int b) safe { return a + b; } // expected-note {{value 2147483648 is outside the range of representable values of type 'int'}}
constexpr int shl(int a, int n) safe { return a << n; } // expected-note {{shift count 32 >= width of type 'int' (32 bits)}}
constexpr int to_int(double d) safe { return d; } // expected-note {{value 1.0E+300 is outside the range of representable values of type 'int'}}
constexpr int a = add(2147483647, 1); // expected-error {{must be initialized by a constant expression}} expected-note {{in call to}}
constexpr int b = shl(1, 32); // expected-error {{must be initialized by a constant expression}} expected-note {{in call to}}
constexpr int c = to_int(1e300); // expected-error {{must be initialized by a constant expression}} expected-note {{in call to}}
constexpr int fine = add(shl(1, 31), 2147483647);
static_assert(fine == -1);
