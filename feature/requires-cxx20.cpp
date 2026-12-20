// '#feature on safety' needs C++20 or later. Below it the directive is a
// fatal error, the only diagnostic, rather than the errors std2 and the
// dialect would give. '#feature off safety' is accepted at any standard.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++17 -fsyntax-only %s 2>&1 | FileCheck %s
// RUN: not %safecxx -std=gnu++14 -fsyntax-only %s 2>&1 | FileCheck %s
// RUN: %safecxx -std=c++17 -fsyntax-only -DOFF_ONLY %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DUSE_IT %s

#ifdef OFF_ONLY
#feature off safety
int plain(int x) { return x; }
#else
// CHECK: requires-cxx20.cpp:[[@LINE+3]]:2: fatal error: '#feature on safety' requires C++20 or later; compile with -std=c++20 or a later standard
// CHECK-NOT: error:
// CHECK: 1 error generated
#feature on safety
void f(int^ p) safe {
  int^ q = p;
}
#endif
