// The unsafe fix-it for a statement, a condition or a match arm that starts
// with a subscript of a std2 container goes before the whole expression,
// 'mut' included. 'v[0]' there is a dereference of the call to operator[],
// which is placed at the ']'.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety
#include <std2.h>

struct Base { virtual ~Base() safe { } int a = 1; };
int get(int* p);

void f(std2::vector<Base>^ v, std2::vector<int*>^ p,
       std2::vector<std2::vector<Base>>^ vv) safe {
  mut v[0] = Base{};
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:3-[[@LINE-1]]:3}:"unsafe { "
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:21-[[@LINE-2]]:21}:" }"
  mut vv[0][1] = Base{};
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:3-[[@LINE-1]]:3}:"unsafe { "
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:25-[[@LINE-2]]:25}:" }"
  if (mut p[0] == nullptr || get(p[0])) { }
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:7-[[@LINE-1]]:7}:"unsafe "
  int x = match (1) { _ => mut p[0] == p[1] ? get(p[0]) : 0; };
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:28-[[@LINE-1]]:28}:"unsafe "
}
