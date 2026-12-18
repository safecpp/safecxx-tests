// A candidate that is not viable only because a mutable reference parameter
// would bind an lvalue outside the mutable context carries a 'mut' fix-it on
// its note, for plain functions, function templates and member templates,
// and parenthesizes an infix operand.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only \
// RUN:   -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety

struct Pool { int n; };
template<int N> struct PoolT { int n; };

void plain(Pool& p); // expected-note {{candidate function not viable: binding a mutable reference for the 1st argument requires 'mut' or '&'}}
template<class T> void tmpl(Pool& p); // expected-note {{candidate function template not viable: binding a mutable reference for the 1st argument requires 'mut' or '&'}}
void ptr(int*& p); // expected-note {{candidate function not viable: binding a mutable reference for the 1st argument requires 'mut' or '&'}}

struct Doc {
  Pool pool;
  PoolT<4> pt;
  int* a;
  int* b;
  bool flag;
  template<class T, int N> T* make(PoolT<N>& p); // expected-note {{candidate function [with T = int, N = 4] not viable: binding a mutable reference for the 1st argument requires 'mut' or '&'}}

  void f() {
    plain(pool); // expected-error {{no matching function for call to 'plain'}}
    // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:11-[[@LINE-1]]:11}:"mut "
    tmpl<int>(pool); // expected-error {{no matching function for call to 'tmpl'}}
    // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:15-[[@LINE-1]]:15}:"mut "
    make<int>(pt); // expected-error {{no matching member function for call to 'make'}}
    // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:15-[[@LINE-1]]:15}:"mut "
    ptr(flag ? a : b); // expected-error {{no matching function for call to 'ptr'}}
    // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:9-[[@LINE-1]]:9}:"mut ("
    // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:21-[[@LINE-2]]:21}:")"
  }
};
