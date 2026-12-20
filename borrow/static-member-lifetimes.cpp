// A call without an object, to a static member function or through a
// function pointer whose type names the lifetimes of the class it is a
// member of, instantiates the class's lifetime parameters for the call: every
// parameter that names one gets the same region, so a borrow stored through
// one argument must outlive the other.
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Holder/(a) { int^/a p; };

struct W/(a) {
  int^/a unused;
  static void put(Holder/a^ h, int^/a p) safe { h->p = p; }
};

void stores_through_static_member() safe {
  std2::vector<int> v { 1 };
  int d = 0;
  Holder h { ^d };
  W::put(^h, ^mut v[0]); // expected-note {{mutable borrow of 'v' created here}}
  mut v.clear(); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  *h.p = 5; // expected-note {{borrow later used here, through 'h'}}
}

void stores_a_local_that_outlives_the_holder() safe {
  int a = 0;
  int d = 0;
  Holder h { ^d };
  W::put(^h, ^a);
  *h.p = 5;
}

struct F/(a) { void (*func)(Holder/a^, int^/a) safe; };

void stores_through_function_pointer(F f) safe {
  std2::vector<int> v { 1 };
  int d = 0;
  Holder h { ^d };
  (f.func)(^h, ^mut v[0]); // expected-note {{mutable borrow of 'v' created here}}
  mut v.clear(); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  *h.p = 5; // expected-note {{borrow later used here, through 'h'}}
}
