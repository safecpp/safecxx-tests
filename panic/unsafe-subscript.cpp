// Unsafe subscripts 'x[i; unsafe]': allowed in a safe context on arrays and
// slices; on a class they call the 'operator[]' that takes a trailing
// 'std2::no_runtime_check'. They print, survive PCH, and are instantiated as
// unsafe.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s | FileCheck %s
// RUN: %safecxx -std=c++20 -fno-exceptions -x c++-header -Xclang -emit-pch %s -o %t/unsafe.pch
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -o - -Xclang -include-pch -Xclang %t/unsafe.pch %s \
// RUN:   | FileCheck %s --check-prefix=IR

// expected-no-diagnostics

#ifndef HEADER
#define HEADER
#feature on safety

using size_t = decltype(sizeof 0);

namespace std2 {
struct no_runtime_check {};
}

struct Vec {
  int data[4];
  const int& operator[](size_t i) const;
  const int& operator[](size_t i, std2::no_runtime_check) const;
};

// CHECK-LABEL: int arrays(
// CHECK: return a[i; unsafe] + s[i; unsafe] + c[i; unsafe] + p[i; unsafe];
int arrays([int; 4] a, const [int; dyn]^ s, size_t i, int* p) {
  int c[2] {};
  return a[i; unsafe] + s[i; unsafe] + c[i; unsafe] + p[i; unsafe];
}

// CHECK-LABEL: int safe_arrays(
int safe_arrays([int; 4] a, const [int; dyn]^ s, size_t i) safe {
  return a[i; unsafe] + s[i; unsafe];
}

// CHECK-LABEL: int vec(
// CHECK: return v[i; unsafe] + v[i];
int vec(Vec v, size_t i) {
  return v[i; unsafe] + v[i];
}

// CHECK-LABEL: template <class T> int generic(T a, size_t i) {
// CHECK: return a[i; unsafe];
template<class T> int generic(T a, size_t i) {
  return a[i; unsafe];
}

#else
#feature on safety

// The unchecked subscripts from the PCH emit no bounds check, nor do the
// instantiations of the template; the checked subscripts do.
// IR-LABEL: define {{.*}} @_Z6arrays15__safecxx_arrayIiLm4EEU6borrowKu15__safecxx_sliceIiEmPi(
// IR-NOT: safecxx.panic
// IR: ret i32
// IR-LABEL: define {{.*}} @_Z3vec3Vecm(
// IR: call {{.*}} @_ZNK3VecixEmN4std216no_runtime_checkE(
// IR: call {{.*}} @_ZNK3VecixEm(
// IR-LABEL: define {{.*}} @_Z7checked15__safecxx_arrayIiLm4EEm(
// IR: safecxx.panic
// IR-LABEL: define {{.*}} @_Z11use_genericm(
// IR: call {{.*}} @_Z7genericI15__safecxx_arrayIiLm4EEEiT_m(
// IR: call {{.*}} @_Z7genericI3VecEiT_m(
// IR-LABEL: define {{.*}} @_Z7genericI15__safecxx_arrayIiLm4EEEiT_m(
// IR-NOT: safecxx.panic
// IR: ret i32
// IR-LABEL: define {{.*}} @_Z7genericI3VecEiT_m(
// IR: call {{.*}} @_ZNK3VecixEmN4std216no_runtime_checkE(
int checked([int; 4] a, size_t i) { return a[i]; }

int use_generic(size_t i) {
  [int; 4] a {1, 2, 3, 4};
  return generic(a, i) + generic(Vec{}, i);
}

#endif
