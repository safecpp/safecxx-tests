// 'T~string' and '"fmt".format(args...)' waiting in a template survive a
// precompiled header and are formatted when the template is instantiated.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/format.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -include-pch -Xclang %t/format.pch \
// RUN:   -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -include-pch -Xclang %t/format.pch \
// RUN:   -Xclang -ast-print %s | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

constexpr bool eq(const char *a, const char *b) {
  while (*a && *a == *b) {
    ++a;
    ++b;
  }
  return *a == *b;
}

template<class T, int N> struct named {
  static constexpr const char *type() { return T~string; }
  static constexpr const char *msg() { return "{} of {}: {}".format(named~string, T~string, N); }
};

// CHECK: return T~string;
// CHECK: return "{} of {}: {}".format(named<T, N>~string, T~string, N);

#else
// expected-no-diagnostics

static_assert(eq(named<long, 3>::type(), "long"));
static_assert(eq(named<long, 3>::msg(), "named<long, 3> of long: 3"));

#endif
