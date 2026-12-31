// A choice alternative can't hold an array whose size is known only when the
// program runs.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s
#feature on safety

void f(int n) {
  choice C { a(int[n]) };
  // CHECK: error: choice alternative 'a' cannot have a payload of variably modified type 'int[n]'
}
