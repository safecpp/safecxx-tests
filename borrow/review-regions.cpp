// Programs with undefined behavior that a review of lifetimes and loans found:
// receivers, closures, function pointers, base classes and bit casts.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety
#include <std2.h>

// 1. arrow member call
struct S {
  std2::vector<int> v;
  int m(const int^ r) safe { mut v.push_back(1); return *r; }
  int own() safe { return mut m(^const v[0]); } // expected-error {{cannot take a mutable address of '*this' while it is borrowed}}
};
int f1(S^ s) safe { return mut s->m(^const s->v[0]); } // expected-error {{cannot take a mutable address of '*s' while it is borrowed}}
int f1b(S^ s) safe { const int^ r = ^const s->v[0]; mut s->m(r); return *r; } // expected-error {{cannot take a mutable address of '*s' while it is borrowed}}
void f1c(S^ const^ s) safe { int n = 0; mut (*s)->m(^const n); } // expected-error {{cannot take a mutable address of '**s': it is reached through a shared borrow}}

// 2. closure
int f2() safe {
  int g = 0;
  const int^ keep = ^const g;
  {
    int y = 1;
    auto f = [p = ^keep, q = ^const y]() mutable safe { *p = q; };
    mut f();
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *keep;
}

// 3. override
struct P0 {
  virtual const int^/static pick/(a)(const int^/a x) const safe = 0;
  virtual ~P0() safe = default;
};
struct P1 : P0 {
  const int^/static pick(const int^/static x) const safe override { return x; } // expected-error {{'pick' needs '/a' to be '/static', which the function that it overrides does not promise}}
};
const int^/static launder(const P0^ p) safe { int y = 1; return p->pick(^const y); }

// 4. lambda with outer lifetimes
int f4/(a)(const int^/a x) safe {
  const int^ keep = x;
  void (*f)(const int^/a, const int^/a^) safe =
      [](const int^/a v, const int^/a^ p) safe { *p = v; };
  { int y = 1; f(^const y, ^keep); } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *keep;
}
auto mk/(a)(const int^/a x) safe {
  return [](const int^/a v, const int^/a^ p) safe { *p = v; };
}
int f4b() safe {
  int g = 0;
  const int^ keep = ^const g;
  auto f = mk(^const g);
  { int y = 1; f(^const y, ^keep); } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *keep;
}

// 5. dyn of an interface template
template<class T> interface src { T last(const self^) safe; };
template<class T> struct St { T v; };
template<class T> impl St<T> : src<T> {
  T last(const self^) safe override { return cpy self->v; }
};
const int^/static f5() safe {
  int y = 1;
  St<const int^> s{^const y};
  const dyn src<const int^>^ d = ^const s; // expected-error {{interface 'src<const int ^>' can't be used with 'dyn': a 'dyn' type doesn't keep the lifetimes of its argument 'const int ^'}}
  return d.src<const int^>::last();
}

// 6. upcast
template<class T> struct Hold { T p; };
template<class T, class U> struct Der : Hold<T> { U q; };
int f6() safe {
  int g = 1;
  Der<const int^, const int^> d{ { ^const g }, ^const g };
  { int y = 1; Hold<const int^>^ b = ^d; b->p = ^const y; } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *d.p;
}
// 6b. aggregate with a base
int f6b() safe {
  int g = 0;
  const int^ keep = ^const g;
  { int y = 1; Der<const int^^, const int^> a{ { ^keep }, ^const y }; *a.p = a.q; } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *keep; // expected-error {{cannot read '*keep' while it is mutably borrowed}}
}

// 7. write through a shared borrow, in a base
template<class T> struct Dt : Hold<T> { };
int f7(const Dt<int^>^ d) safe { int^ x = ^*d->p; int^ y = ^*d->p; *x = 1; *y = 2; return *x; } // expected-error 2 {{cannot mutably borrow '*(*d).p': it is reached through a shared borrow}}

// 8. structured binding
struct T2/(a) { const int^/a a; int b; };
const int^/static f8() safe {
  int y = 1;
  T2 t{^const y, 2};
  auto [a, b] = t;
  auto f = [a]() safe -> const int^/static { return a; };
  return f(); // expected-error {{'y' goes out of scope while it is still borrowed}}
}

// 9. bit_cast
const int^/static f9() safe {
  int y = 1;
  unsigned long n = __builtin_bit_cast(unsigned long, ^const y);
  return __builtin_bit_cast(const int^, n); // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
}
void f9b(int^ a) safe { int^ b = __builtin_bit_cast(int^, a); *a = 1; *b = 2; *a = 3; *b = 4; } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}

// 10. derived destructor
template<class T> struct Dd : Hold<T> { Dd(T a) safe : Hold<T>{a} {} ~Dd() safe { *this->p = 7; } };
auto f10/(a)(Dd<int^/a> d) safe -> int^/a { return ^*d.p; } // expected-error {{cannot drop 'd' while it is mutably borrowed}}
int f10b() safe {
  int n = 1;
  int^ r;
  { Dd<int^> d(^n); r = ^*d.p; } // expected-error {{cannot drop 'd' while it is mutably borrowed}}
  return *r;
}

// 11. virtual base
struct V { int x; };
struct L : virtual V { }; struct R : virtual V { };
struct M : L, R { };
void f11() safe { M m{}; int^ a = ^m.L::x; int^ b = ^m.R::x; *a = 1; *b = 2; *a = 3; } // expected-error {{cannot mutably borrow 'm.x' while it is mutably borrowed}}
