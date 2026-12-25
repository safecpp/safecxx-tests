// What std2::box<base> rejects: a derived object that borrows something the
// base doesn't show, a base without a virtual destructor or that isn't an
// accessible base, and the members that would copy or take a part of the
// object.
// REQUIRES: safecxx, safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using std2::box;

struct shape {
  virtual int area() const safe { return 0; }
  virtual ~shape() safe {}
};
struct view/(a) final : shape {
  const int^/a p;
  explicit view(const int^/a p) safe : p(p) {}
  int area() const safe override { return *p; }
};

void hidden_borrow(int n) safe {
  box<shape> b = box<view>(view(^const n));
} // expected-error {{'n' goes out of scope while it is still borrowed}}
box<shape> returned/(a)(const int^/a n) safe {
  return box<view>(view(n)); // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}

// The lifetime of the base is not the one that the object borrows for.
template<class T+> struct holder {
  T value;
  explicit holder(T t) safe : value(rel t) {}
  virtual ~holder() safe {}
};
struct held : holder<const int^/static> {
  explicit held(const int^/static p) safe : holder<const int^/static>(p) {}
};
void base_with_lifetimes(box<held> h) safe {
  box<holder<const int^>> b = rel h; // expected-error {{no viable conversion}}
}

struct plain { int n; };
struct more : plain { int m; };
struct open { virtual int f() const safe { return 0; } };
struct opened : open {};
struct hidden : private shape {};
struct unrelated { int n; };
void bases(box<more> a, box<opened> b, box<hidden> c, box<unrelated> d) safe {
  box<plain> w = rel a; // expected-error {{no viable conversion}}
  box<open> x = rel b; // expected-error {{no viable conversion}}
  box<shape> y = rel c; // expected-error {{no viable conversion}}
  box<shape> z = rel d; // expected-error {{no viable conversion}}
}
void downcast(box<shape> a) safe {
  box<view> b = rel a; // expected-error {{no viable conversion}}
}

// expected-error@*:* {{a box of a base class can't be copied: the object may be of a derived class}}
// expected-error@*:* {{copying 'shape' is unsafe in a safe context}}
void parts(box<shape> a, box<shape> b) safe {
  box<shape> c = cpy a;
  shape d = (rel b).into_inner(); // expected-error {{invalid reference to function 'into_inner'}}
}
