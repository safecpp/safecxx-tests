// Tuple types survive a precompiled header: a tuple type written after the
// PCH is the same type as the one written before it, and new tuple types
// use the template from the PCH. Tuple types mangle as specializations of
// __safecxx_tuple.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/tuple.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -include-pch -Xclang %t/tuple.pch %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - -Xclang -include-pch -Xclang %t/tuple.pch %s \
// RUN:   | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

using P = (int, double);
template<class... Ts> using Tup = (Ts..., );
inline P make_pair() { return P{ 1, 2.5 }; }

#else
#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

static_assert(same<P, (int, double)>);
static_assert(same<Tup<char, char>, (char, char)>);
static_assert(sizeof((char, short)) == 4);

// CHECK: define {{.*}} @_Z4take15__safecxx_tupleIJidEE(
// CHECK: define {{.*}} @_Z5take215__safecxx_tupleIJS_IJciEEbEE(
// CHECK: define {{.*}} @_Z5take315__safecxx_tupleIJEE(
// CHECK: define {{.*}} @_Z8use_pairv(
// CHECK: call {{.*}} @_Z9make_pairv(
void take(P) {}
void take2(((char, int), bool)) {}
void take3(()) {}
void use_pair() { P p = make_pair(); }

// expected-no-diagnostics
#endif
