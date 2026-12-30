// Member packs survive a precompiled header and are instantiated from it,
// and their members are laid out and initialized in order.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/mp.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Wno-c++26-extensions \
// RUN:   -Xclang -include-pch -Xclang %t/mp.pch %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -o - -Wno-c++26-extensions \
// RUN:   -Xclang -include-pch -Xclang %t/mp.pch %s | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

template<typename... Ts>
struct Tup {
  Ts... m;
  constexpr int sum() const { return (0 + ... + m); }
  int last() const { return m...[sizeof...(Ts) - 1]; }
};

#else
// expected-no-diagnostics

static_assert(Tup<int, int, int>{ 1, 2, 3 }.sum() == 6);
static_assert(sizeof(Tup<char, int, char>) == 12);

// CHECK: %struct.Tup = type { i8, i32, i64 }
// CHECK-LABEL: define {{.*}}@_Z4lastv
// CHECK: call {{.*}}@_ZNK3TupIJciyEE4lastEv
// CHECK-LABEL: define linkonce_odr {{.*}}@_ZNK3TupIJciyEE4lastEv
// CHECK: %"m#2" = getelementptr inbounds nuw i8, ptr %{{.*}}, i64 8
// CHECK: load i64, ptr %"m#2"
int last() {
  Tup<char, int, unsigned long long> t { 'a', 2, 3 };
  return t.last();
}

#endif
