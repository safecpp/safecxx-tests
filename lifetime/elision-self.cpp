// Return-type lifetime elision when a function has more than one lifetime
// parameter, as in Circle 226:
//  - a borrowed 'self' gives the elided return its borrow lifetime;
//  - otherwise, if exactly one parameter has lifetimes, the return takes that
//    parameter's borrow lifetime (or its only lifetime).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct G/(a) {
  const int^/a p;
  int n;
  const int^ mine(const self^) safe { return ^self->n; }
  const int^ two(const self^, const int^ y) safe { return ^self->n; }
};

// The self rule also applies in an instantiated class template.
template<class T>
struct H/(a) {
  const T^/a p;
  T n;
  const T^ mine(const self^) safe { return ^self->n; }
};

// One parameter with lifetimes: its borrow lifetime.
const int^ freef(const G^ g) safe { return ^g->n; }

// One parameter with one lifetime, not a borrow.
struct W/(a) { const int^/a p; };
const int^ byval(W w) safe { return w.p; }

// A borrow's own lifetime is invented before its pointee's, so in each
// signature 'a' is the borrow and 'b' the class's lifetime.
static_assert(__is_same(decltype(&G::mine),
                        auto (*)/(a, b)(const G/b ^/a) safe -> const int^/a));
static_assert(__is_same(decltype(&G::two),
                        auto (*)/(a, b, c)(const G/b ^/a, const int^/c) safe
                            -> const int^/a));
static_assert(__is_same(decltype(&H<int>::mine),
                        auto (*)/(a, b)(const H<int>/b ^/a) safe
                            -> const int^/a));
static_assert(__is_same(decltype(freef),
                        auto/(a, b)(const G/b ^/a) safe -> const int^/a));
static_assert(__is_same(decltype(byval), auto/(a)(W/a) safe -> const int^/a));
// The other choice of lifetime for the return is a different type.
static_assert(!__is_same(decltype(freef),
                         auto/(a, b)(const G/b ^/a) safe -> const int^/b));

// A dependent class template as the return type: its own lifetime parameter
// is elided to self's borrow; it does not take a fresh lifetime.
template<class T>
struct V/(a) {
  const T^/a p;
  V(const T^/a p) safe : p(p) { }
};

template<class T>
struct S {
  T n;
  V<T> get(const self^) safe { return V<T>(^self->n); }
};

static_assert(__is_same(decltype(&S<int>::get),
                        auto (*)/(a)(const S<int>^/a) safe -> V<int>/a));

int use() safe {
  int x = 1;
  G g { ^const x, 2 };
  H<int> h { ^const x, 3 };
  S<int> s { 4 };
  V<int> v = s.get();
  return *g.mine() + *h.mine() + *freef(g) + *g.two(x) + *v.p;
}

#ifndef PRINT
// Two parameters with lifetimes and no self: elision fails.
const int^ freetwo(const G^ g, const int^ y) safe; // expected-error {{cannot infer the lifetime of the return type: the function has 3 lifetime parameters}} expected-note {{consider introducing a named lifetime parameter 'a'}}
#endif
