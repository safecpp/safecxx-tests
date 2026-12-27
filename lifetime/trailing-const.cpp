// 'const' can follow the lifetime arguments of the type it qualifies.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S/(a) { int^/a p; };
template<class T> struct opt { T t; };

void param/(a)(S/a const^/a x, opt<S/a const^/a> y) safe {
  *x->p = 1; // expected-error {{cannot write to '*x->p': it is reached through a shared borrow}}
}
struct Members/(a) { opt<S/a const^/a> x; S/a const^/a y; };
static_assert(__is_same(opt<S const^>, opt<const S^>));
void twice/(a)(const S/a const^/a x) safe; // expected-warning {{duplicate 'const' declaration specifier}}
