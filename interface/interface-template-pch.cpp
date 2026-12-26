// An interface template survives a precompiled header and the printing of
// the AST: its specializations are named, implemented and called there.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/template.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -include-pch -Xclang %t/template.pch %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s > %t/print.txt
// RUN: FileCheck %s < %t/print.txt

#ifndef HEADER
#define HEADER
#feature on safety

template<class T>
interface from {
  static self_type from(T value) safe;
};

// CHECK: template <class To, class From> requires (impl<To, from<From>>) To into(From x) safe
template<class To, class From>
requires(impl<To, from<From>>)
To into(From x) safe { return impl<To, from<From>>::from(rel x); }

struct Any { unsigned long size; };
// CHECK: impl Any : from<T>
template<class T>
impl Any : from<T> {
  static Any from(T) safe override { return Any{ sizeof(T) }; }
};

// CHECK: impl long : from<int>
impl long : from<int> {
  static long from(int v) safe override { return v; }
};

#else

// expected-no-diagnostics
#feature on safety

impl long : from<char> {
  static long from(char v) safe override { return v; }
};
static_assert(impl<long, from<int>> && impl<long, from<char>>);
static_assert(!impl<long, from<short>>);
long f() safe { return into<long>(1) + into<long>('a'); }
unsigned long g() safe { return into<Any>(2.0).size; }

#endif
