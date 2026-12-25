// What std2::rc<dyn I> and std2::arc<dyn I> reject: an object that outlives
// what it borrows, one without an impl or that isn't send and sync, writing
// to the shared object, and the members that need the size of the object.
// REQUIRES: safecxx, safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using std2::arc;
using std2::rc;

interface shape {
  int area(const self^) safe;
  void grow(self^) safe;
};
struct view/(a) { const int^/a p; };
impl view : shape {
  int area(const self^) safe override { return *self->p; }
  void grow(self^) safe override {}
};

void rc_destroyed_late() safe {
  int n = 0;
  rc<dyn shape> r = rc<view>(view{^const n});
  n = 1; // expected-error {{cannot write to 'n' while it is borrowed}}
}
void arc_destroyed_late() safe {
  int n = 0;
  arc<dyn shape> r(view{^const n});
  n = 1; // expected-error {{cannot write to 'n' while it is borrowed}}
}
rc<dyn shape> returned/(a)(const int^/a n) safe {
  return rc<view>(view{n}); // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}

struct other { int x; };
void no_impl() safe {
  rc<dyn shape> r = rc<other>(other{1}); // expected-error {{no viable conversion}}
  arc<dyn shape> a = arc<other>(other{1}); // expected-error {{no viable conversion}}
}

struct pointer { int* p; };
impl pointer : shape {
  int area(const self^) safe override { return 0; }
  void grow(self^) safe override {}
};
void not_send() safe {
  arc<dyn shape + send + sync> a = arc<pointer>(pointer{nullptr}); // expected-error {{no viable conversion}}
}

void writes(rc<dyn shape> r, arc<dyn shape> a) safe {
  mut r->grow(); // expected-error 1+{{}}
  mut a->grow(); // expected-error 1+{{}}
}

void needs_a_size(rc<dyn shape> r, arc<dyn shape> a) safe {
  auto v = (rel r).try_unwrap(); // expected-error {{no member named 'try_unwrap'}}
  auto w = mut a.make_mut(); // expected-error {{no member named 'make_mut'}}
}
