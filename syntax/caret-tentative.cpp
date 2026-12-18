// 'T ^ b' is a borrow declarator wherever a declaration or type-id is
// possible and T names a type, and XOR otherwise.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

using T = int;
template <class U> struct S { };

void param(T ^ p);
using Alias = T ^;
typedef T ^ TD;

template <class U>
int deref(U ^ p) { return *p; }

// A borrow member needs a class lifetime to borrow for; without one it is
// /static, and storing q would need q to outlive /static.
struct Member/(a) {
  T ^/a m;
  Member(T ^/a q) : m(q) { }
};

void contexts() {
  int x = 1;
  for (T ^ b = ^x; ; ) {
    (void)b;
    break;
  }
  if (T ^ c = ^x; true)
    (void)c;
  switch (T ^ d = ^x; *d) {
  default:
    break;
  }
  S<T ^> s;
  (void)s;
  (void)sizeof(T ^);
  (void)alignof(T ^);
  T ^ *pb = nullptr;
  (void)pb;
  T ^ *nb = new T ^ (^x);
  delete nb;
  auto l = [](T ^ p) { return *p; };
  (void)l(^x);
  (void)deref<T>(^x);
  Member mem(^x);
  (void)mem;
  Alias al = ^x;
  TD td = ^x;
  (void)al;
  (void)td;
}

void xor_contexts() {
  int x = 1;
  int y = 2;
  for (int i = x ^ y; i; i = 0) { }
  if (x ^ y) { }
  int z = sizeof(x) ^ 1;
  int w = (x) ^ (y);
  (void)z;
  (void)w;
}
