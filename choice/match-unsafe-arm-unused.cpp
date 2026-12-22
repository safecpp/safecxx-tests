// 'unsafe' before the body of a match arm that holds no unsafe operation gets
// a warning and a fix-it that removes it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s --implicit-check-not=fix-it:

#feature on safety

int f(int x, int* p) safe {
  return match (x) {
    0 => unsafe *p;
    1 => unsafe x + 1;     // expected-warning {{unnecessary 'unsafe' match arm: it contains no unsafe operation}}
    2 => unsafe { x + 2; } // expected-warning {{unnecessary 'unsafe' match arm}}
    3 => unsafe return x;  // expected-warning {{unnecessary 'unsafe' match arm}}
    _ => 4;
  };
}

// CHECK: fix-it:"{{.*}}":{12:10-12:17}:""
// CHECK: fix-it:"{{.*}}":{13:10-13:17}:""
// CHECK: fix-it:"{{.*}}":{14:10-14:17}:""
