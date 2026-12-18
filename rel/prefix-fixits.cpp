// The 'cpy' and 'mut' fix-its parenthesize an infix or conditional
// expression, which the prefix would otherwise bind only the first operand
// of, and every instantiation of a template shares one fix-it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only \
// RUN:   -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety

struct S { S(); S(const S&); ~S(); };
struct T { T(); T(const T&); ~T(); };

void pick(bool b, S x, S y) {
  S r = b ? x : y; // expected-error {{implicit copy from an lvalue of type 'S'}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:9-[[@LINE-1]]:9}:"cpy ("
  // CHECK-NEXT: fix-it:"{{.*}}":{[[@LINE-2]]:18-[[@LINE-2]]:18}:")"
  S q = x; // expected-error {{implicit copy from an lvalue of type 'S'}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:9-[[@LINE-1]]:9}:"cpy "
}

void bump(bool b, int x, int y) {
  int& r = b ? x : y; // expected-error {{binding a mutable reference of type 'int &' to an lvalue requires 'mut' or '&'}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:12-[[@LINE-1]]:12}:"mut ("
  // CHECK-NEXT: fix-it:"{{.*}}":{[[@LINE-2]]:21-[[@LINE-2]]:21}:")"
}

template <typename U> struct Holder {
  U v;
  explicit Holder(const U& u) : v(u) {} // expected-error 2 {{implicit copy from an lvalue}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:35-[[@LINE-1]]:35}:"cpy "
  // CHECK-NOT: fix-it:"{{.*}}":{[[@LINE-2]]:35
};
void hold(S s, T t) {
  Holder<S> hs(s); // expected-note {{in instantiation of member function}}
  Holder<T> ht(t); // expected-note {{in instantiation of member function}}
}
