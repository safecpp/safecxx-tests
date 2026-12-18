// Type comparisons in expressions, as in Circle 226: under safety a
// simple-type-specifier followed by '==' or '!=' and another
// simple-type-specifier is a bool constant that compares the types,
// cv-qualifiers included. Elsewhere a type name in an expression is still an
// error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=legacy -DLEGACY %s

#ifndef LEGACY
#feature on safety

using I = int;
static_assert(I == int);
static_assert(int != double);
static_assert(!(int == double));
constexpr bool b1 = int == I;
static_assert(b1);
static_assert(decltype(1) == int);
static_assert(decltype(1L) != int);
static_assert(I == int && double == double);
static_assert(int == int == true);
static_assert(decltype(b1) != bool && decltype(b1) == decltype(b1)); // const bool
static_assert(::I == I);

namespace n { struct S { }; template<class T> struct W { }; }
static_assert(n::S == n::S);
static_assert(n::W<int> != n::W<long>);

template<typename T> constexpr bool is_int = T == int;
static_assert(is_int<int> && !is_int<long>);

template<typename T> int f() {
  if constexpr (T == int) return 1;
  else return 2;
}
static_assert(sizeof(f<int>()) == sizeof(int));

// Tuple types, as in the draft's tuple examples.
using T2 = (int, double);
void g() {
  auto t2 = (5, 3.14);
  static_assert(T2 == decltype(t2));
  auto x = t2.1;
  static_assert(double == decltype(x));
}

// Ordinary comparisons are unaffected.
int h(int a, int b) { return a == b ? 1 : a != b; }

void errors() {
  (void)(int == 5); // expected-error {{expected a type}}
}
#else
using I = int;
bool b = I == int; // legacy-error {{expected '(' for function-style cast or type construction}} \
                   // legacy-error {{expected expression}}
#endif
