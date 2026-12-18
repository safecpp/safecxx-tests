// The lifetime-parameter-list of a class is stored in a precompiled header
// with the class (class-lifetime-module.cpp is the same through a module): its parameters, so the class can be named
// with lifetime arguments, and its outlives-constraints. Code that reaches
// the class through either is checked as if it had been included as text.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -include %s %s
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/classes.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -include-pch -Xclang %t/classes.pch %s

#ifndef HEADER
#define HEADER
#feature on safety

struct view/(a) { const int^/a p; };
struct two/(a, b where a : b) {
  const int^/a p;
  const int^/b q;
};
template<class T> struct holder/(a) {
  const T^/a p;
  const T^/a get(const self^) safe { return self->p; }
};
inline auto pick/(a)(view/a v) safe -> const int^/a { return v.p; }
#else
#feature on safety

// The class takes a lifetime argument.
auto first/(a)(view/a v) safe -> const int^/a { return v.p; }

// 'a : b' is known: what lives for a lives for b.
auto longer_as_shorter/(a, b)(two/a/b t) safe -> const int^/b { return t.p; }
auto shorter_as_longer/(a, b)(two/a/b t) safe -> const int^/a { // expected-note {{declare it with the outlives-constraint 'b : a'}}
  return t.q; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}

// An object of the class holds its borrow.
int dangling() safe {
  const int^ keep;
  {
    int x = 1;
    view v{^const x}; // expected-note {{shared borrow of 'x' created here}}
    keep = pick(v);
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  return *keep; // expected-note {{borrow later used here}}
}

int through_template() safe {
  const int^ keep;
  {
    int x = 1;
    holder<int> h{^const x}; // expected-note {{shared borrow of 'x' created here}}
    keep = h.get();
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  return *keep; // expected-note {{borrow later used here}}
}
#endif
