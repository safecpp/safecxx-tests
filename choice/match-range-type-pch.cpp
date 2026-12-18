// Range and type patterns survive a precompiled header: the bounds, the
// type and the or-pattern a type pattern is resolved to are read back, and
// templates using them are instantiated from the header.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fno-exceptions -x c++-header \
// RUN:   -Xclang -emit-pch %s -o %t/match.pch
// RUN: %safecxx -std=c++20 -fno-exceptions \
// RUN:   -Xclang -include-pch -Xclang %t/match.pch %s -o %t/match.exe
// RUN: %t/match.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -fsyntax-only \
// RUN:   -Xclang -include-pch -Xclang %t/match.pch \
// RUN:   -Xclang -ast-dump-all -Xclang -ast-dump-filter=wide_or_small %s \
// RUN:   | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

choice num {
  small(short),
  wide(long long),
  wide2(long long)
};

inline int wide_or_small(num n) {
  return match(n) {
    {long long}(x @ 1..=9) => (int)x;
    {short}(..0) => -1;
    _ => 0;
  };
}

template <class T, int Hi> int below(num n) {
  return match(n) {
    {T}(x @ ..(Hi)) => (int)x;
    _ => 100;
  };
}

#else
#feature on safety

extern "C" void abort();

int main() {
  if (wide_or_small(.wide2(5)) != 5 || wide_or_small(.wide(10)) != 0 ||
      wide_or_small(.small(-3)) != -1 || wide_or_small(.small(3)) != 0)
    abort();
  if (below<long long, 3>(.wide2(2)) != 2 ||
      below<long long, 3>(.wide(3)) != 100 ||
      below<short, 3>(.small(1)) != 1 || below<short, 3>(.wide(1)) != 100)
    abort();
  return 0;
}

#endif

// CHECK-LABEL: FunctionDecl {{.*}} imported {{.*}} wide_or_small 'int (num)'
// CHECK:      SafeCxxMatchExpr {{.*}} 'int' arms 3
// CHECK:      |-SafeCxxPattern {{.*}} type 'long long'
// CHECK-NEXT: | |-SafeCxxPattern {{.*}} or
// CHECK-NEXT: | | |-SafeCxxPattern {{.*}} alternative .wide index 1
// CHECK-NEXT: | | | `-SafeCxxPattern {{.*}} binding Binding {{.*}} 'x' 'long long'
// CHECK-NEXT: | | |   `-SafeCxxPattern {{.*}} range ..=
// CHECK:      | | `-SafeCxxPattern {{.*}} alternative .wide2 index 2
// CHECK-NEXT: | |   `-SafeCxxPattern {{.*}} binding Binding {{.*}} 'x' 'long long'
// CHECK:      | `-SafeCxxPattern {{.*}} binding 'x'
// CHECK-NEXT: |   `-SafeCxxPattern {{.*}} range ..=
