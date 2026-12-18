// Array types survive a precompiled header: an array type written after the
// PCH is the same type as the one written before it, new array types use the
// template from the PCH, and a specialization from the PCH keeps its
// elements field. Array types mangle as specializations of __safecxx_array.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/array.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -include-pch -Xclang %t/array.pch %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - -Xclang -include-pch -Xclang %t/array.pch %s \
// RUN:   | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

using A = [int; 3];
template<class T> using Pair = [T; 2];
inline A make_array() { return A{1, 2, 3}; }

#else
#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

static_assert(same<A, [int; 3]>);
static_assert(same<Pair<char>, [char; 2]>);
static_assert(sizeof([short; 5]) == 10);

// CHECK: define {{.*}} @_Z4take15__safecxx_arrayIiLm3EE(
// CHECK: define {{.*}} @_Z5take215__safecxx_arrayIS_IcLm2EELm3EE(
// CHECK: define {{.*}} @_Z9use_arrayv(
// CHECK: call {{.*}} @_Z10make_arrayv(
void take(A) {}
void take2([[char; 2]; 3]) {}
int use_array() { A a = make_array(); return a[2]; }

// expected-no-diagnostics
#endif
