// The borrow checker's "declare it with the outlives-constraint" note carries
// a fix-it adding the constraint to the function's lifetime parameters: a
// new where-clause, or one more constraint in an existing one.
// Inputs/outlives-fixits-applied.cpp has the fix-its applied.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s --implicit-check-not=fix-it:
// RUN: %safecxx -std=c++20 -fsyntax-only %S/Inputs/outlives-fixits-applied.cpp

#feature on safety

auto get/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a { // expected-note {{declare it with the outlives-constraint 'b : a' in the function's lifetime parameters}}
  return y; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}
// CHECK: fix-it:"{{.*}}":{12:15-12:15}:" where b : a"

auto get2/(a, b, c where c : a)(const int^/a x, const int^/b y, const int^/c z) safe -> const int^/a { // expected-note {{declare it with the outlives-constraint 'b : a' in the function's lifetime parameters}}
  return y; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}
// CHECK: fix-it:"{{.*}}":{17:31-17:31}:", b : a"

auto to_static/(a)(const int^/a x) safe -> const int^/static { // expected-note {{declare it with the outlives-constraint 'a : static' in the function's lifetime parameters}}
  return x; // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}
// CHECK: fix-it:"{{.*}}":{22:18-22:18}:" where a : static"
