// Declarations and types that MIGRATION_FRICTION.md records as awkward to port
// and that work.
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety
#include <std2.h>

// The qualifiers of a borrow may follow its lifetime.
auto inner/(a, b)(int const^/b const^/a x) safe -> const int^/a { return *x; }
void same/(a, b)(int^ const/a ^/b x, int^/a const^/b y, int^/a const ^/b z) safe {
  int^/a const^/b k = z;
  k = y;
}

// Lifetime arguments before '::'.
struct A/(a) {
  const int^/a p;
  static int f(const int^/a x) safe { return *x; }
};
template <class T> struct B/(a) { const T^/a p; static int g(const T^/a x) safe { return 2; } };
namespace ns { struct C/(a, b) { const int^/a p; const int^/b q; static int h(const int^/a, const int^/b) safe { return 3; } }; }
int qualified/(a)(const int^/a x) safe {
  int n = A/a::f(x) + A/static::f(x);
  A/a::f(x);
  if (A/a::f(x) == 0) return A/a::f(x);
  return n + ns::C/a/a::h(x, x);
}
const int a = 2;
namespace d { const int k = 3; }
int division(int n) safe { return n /a + n /d::k; }

// The address of a specialization whose argument names a lifetime.
template <class T> int sizeof_(T) safe { return sizeof(T); }
int address/(l)(const int^/l x) safe {
  auto f = &sizeof_<const int^/l>;
  int (*g)(const int^) safe = &sizeof_<const int^/l>;
  int (*w)(int) safe = &sizeof_<const int^/l>; // expected-error {{does not match required type}} expected-note@-4 {{candidate template ignored}}
  return f(x) + g(x);
}

// '()' is the unit value.
() unit() safe { return (); }
std2::expected<(), int> check(int n) safe {
  if (n < 0) return .err(n);
  return .ok(());
}
template <class T> void sink(T) safe {}
void units() safe { auto x = (); sink(()); () y = (,); }

// A variable whose class can't be default-initialized may be given its value
// later, and may not be used before that.
struct V/(a) { const int^/a p; };
int later(bool c) safe {
  std2::box<int> b;
  if (c) b = std2::box<int>(1); else b = std2::box<int>(2);
  int i = 3;
  V v;
  v = V{^const i};
  return *b + *v.p;
}
int too_early(bool c) safe {
  std2::box<int> b; // expected-note {{declared here}}
  if (c) b = std2::box<int>(1);
  return *b; // expected-error {{uninitialized}}
}
// Such an object gets its value as a whole, not member by member: a member
// doesn't stand for what the constructor does.
struct Poly { int n; explicit Poly(int k) safe : n(k) {} virtual int f() const safe { return n; } virtual ~Poly() safe {} };
struct Pair { Poly a; int b; };
int member_first() safe {
  Poly v; // expected-note {{'v' declared here}}
  v.n = 1; // expected-error {{cannot use uninitialized object 'v' of type 'Poly'}}
  return v.f();
}
int member_after_drop(Poly p, Pair q) safe {
  drp p; // expected-note {{dropped here}}
  p.n = 1; // expected-error {{cannot use 'p' of type 'Poly' after it was dropped}}
  drp q.a; // expected-note {{dropped here}}
  q.a.n = 1; // expected-error {{cannot use 'q.a' of type 'Poly' after it was dropped}}
  q.b = 2;
  return p.f();
}
int member_later() safe {
  Poly v;
  v = Poly(1);
  v.n = 2;
  Pair q;
  q = Pair{Poly(1), 2};
  drp q.a;
  q.a = Poly(3);
  q.a.n = 4;
  return v.f() + q.a.f();
}
struct Plain { int a, b; };
int plain_members() safe { Plain p; p.a = 1; p.b = 2; return p.a + p.b; }
int not_safe() {
  std2::box<int> b; // expected-error {{no matching constructor}} expected-note@*:* 1+ {{candidate}}
  return 0;
}

// 'drp' uses a borrow, as Rust's 'drop' does, and so does a statement that
// names what it refers to.
void uses() safe {
  int i = 1;
  const int^ r = ^const i; // expected-note {{borrow of 'i' created here}}
  i = 2; // expected-error {{cannot write to 'i' while it is borrowed}}
  drp r; // expected-note {{later used here}}
  const int^ s = ^const i; // expected-note {{borrow of 'i' created here}}
  i = 3; // expected-error {{cannot write to 'i' while it is borrowed}}
  *s; // expected-note {{later used here}} expected-warning {{unused}}
}
void ends() safe {
  int i = 1;
  const int^ r = ^const i;
  drp r;
  i = 2;
}

// An array of a class template specialization that nothing instantiated.
template <class T> struct NoCopy { NoCopy(T) safe; NoCopy(const NoCopy&) = delete; ~NoCopy() safe; };
void arrays() safe { [NoCopy<int>; 2] x{NoCopy<int>(1), NoCopy<int>(2)}; }

// A constraint that a member function needs is named by the error.
struct M/(a) {
  const int^/a x;
  static M make/(b)(const int^/a x) safe { return M{x}; } // expected-error {{/a must outlive}} \
                                                           // expected-warning {{lifetime parameter 'b' of the function isn't used}}
};
