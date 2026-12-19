// With C++26 reflection enabled, '^^' lexes as a single token. In a type it
// splits into two borrow declarators, both in declarations and in tentatively
// parsed type-ids.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++26 -Xclang -freflection -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

using T = int;
template <class U> struct S { };

void param(int^^ p);
using Alias = T^^;

void borrow_of_borrow() safe {
  int x = 1;
  int^ a = ^x;
  int^^ aa = ^a;
  T^^ ta = ^a;
  int^^ ab = ^ ^x;
  (void)aa;
  (void)ta;
  (void)ab;
}

void type_ids() {
  S<T^^> s;
  (void)s;
  (void)sizeof(T^^);
}
