// What C++26 reflection gives for the dialect's types today. The Clang this
// fork is based on parses '^^' but can reflect only fundamental types, and
// has no splices and no std::meta, so a borrow type, a choice and a class
// with a lifetime parameter are rejected as any class is. When this test
// starts failing because reflection has arrived, the new types need tests of
// their own: what a reflection of each gives, and that code spliced into a
// safe function is checked.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++26 -Xclang -freflection -fsyntax-only -Xclang -verify %s

struct Legacy { int n; };
constexpr auto fundamental = ^^int;
constexpr auto legacy = ^^Legacy; // expected-error {{unknown or unimplemented reflectable entity}}

#feature on safety

choice E { a(int), b };
struct V/(a) { const int^/a p; };
using B = int^;

constexpr auto still_fundamental = ^^int;
constexpr auto borrow = ^^B; // expected-error {{unknown or unimplemented reflectable entity}}
constexpr auto a_choice = ^^E; // expected-error {{unknown or unimplemented reflectable entity}}
constexpr auto with_lifetime = ^^V; // expected-error {{unknown or unimplemented reflectable entity}}

// The borrow syntax is unaffected: '^^' in a type is two borrows.
int borrows() safe {
  int x = 1;
  int^ a = ^x;
  int^^ aa = ^a;
  **aa = 2;
  return x;
}
