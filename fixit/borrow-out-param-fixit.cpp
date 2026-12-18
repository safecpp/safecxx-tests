// '&x' passed for a borrow of x's type gets a fix-it: '^x' for a mutable
// borrow. For a shared borrow, which is formed from 'x' implicitly, the
// candidate note already removes the '&'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only \
// RUN:   -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety

struct Fp { int f; };

void out(int^ n) safe { *n = 1; } // expected-note 2 {{candidate function not viable: no known conversion from}}
void read(const Fp^ p); // expected-note {{candidate function not viable: no known conversion from 'Fp *' to 'const Fp ^' for 1st argument; remove &}}
void overloaded(int^ n); // expected-note {{candidate function not viable: no known conversion from 'int *' to 'int ^' for 1st argument}}
void overloaded(int^ n, int m); // expected-note {{candidate function not viable: requires 2 arguments, but 1 was provided}}

void calls() {
  int a = 0;
  Fp fp{1};
  const int c = 0;
  out(&a); // expected-error {{no matching function for call to 'out'}} \
           // expected-note {{write '^' to borrow the object mutably}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:7-[[@LINE-2]]:8}:"^"
  read(&fp); // expected-error {{no matching function for call to 'read'}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:8-[[@LINE-1]]:9}:""
  // CHECK-NOT: fix-it:"{{.*}}":{[[@LINE-2]]:8-[[@LINE-2]]:9}:""
  overloaded(&a); // expected-error {{no matching function for call to 'overloaded'}} \
                  // expected-note {{write '^' to borrow the object mutably}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:14-[[@LINE-2]]:15}:"^"
  out(&c); // expected-error {{no matching function for call to 'out'}}
}
