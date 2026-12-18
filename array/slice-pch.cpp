// Slice types survive a precompiled header and mangle as the vendor
// extended type u15__safecxx_sliceI<element>E; qualifiers on a slice are
// those of its elements.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/slice.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -include-pch -Xclang %t/slice.pch %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - -Xclang -include-pch -Xclang %t/slice.pch %s \
// RUN:   | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

using S = [int; dyn];
using CS = const [char; dyn];
template<class T> using Slice = [T; dyn];
struct Holder { [int; dyn]* p; };

#else
#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

static_assert(same<S, [int; dyn]>);
static_assert(same<CS, [const char; dyn]>);
static_assert(same<Slice<double>, [double; dyn]>);
static_assert(sizeof(Holder) == 2 * sizeof(void *));

// A pointer to a slice is passed as its address and length.
// CHECK: define {{.*}} @_Z4takePu15__safecxx_sliceIiE(ptr {{.*}}, i64 {{.*}})
// CHECK: define {{.*}} @_Z5take2PKu15__safecxx_sliceIcE(
// CHECK: define {{.*}} @_Z5take3U6borrowu15__safecxx_sliceIA3_iE(
void take(S*) {}
void take2(CS*) {}
void take3([int[3]; dyn]^) {}

// expected-no-diagnostics
#endif
