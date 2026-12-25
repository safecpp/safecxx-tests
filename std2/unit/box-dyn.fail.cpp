// What std2::box<dyn I> rejects: an object that outlives what it borrows, one
// without an impl or that isn't send, one allocated by its own class, and the
// members of box that need the size of the object.
// REQUIRES: safecxx, safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using std2::box;

interface shape { int area(const self^) safe; };
struct square { int side; };
impl square : shape {
  int area(const self^) safe override { return self->side * self->side; }
};
struct view/(a) { const int^/a p; };
impl view : shape { int area(const self^) safe override { return *self->p; } };

void outlives_local() safe {
  box<dyn shape> b = box<square>(square{1});
  {
    int n = 0;
    b = box<view>(view{^const n});
  } // expected-error {{'n' goes out of scope while it is still borrowed}}
}

// The object may use what it borrows when it is destroyed.
void destroyed_late() safe {
  int n = 0;
  box<dyn shape> b = box<view>(view{^const n});
  n = 1; // expected-error {{cannot write to 'n' while it is borrowed}}
}

box<dyn shape> returned/(a)(const int^/a n) safe {
  return box<view>(view{n}); // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}

struct other { int x; };
void no_impl() safe {
  box<dyn shape> b = box<other>(other{1}); // expected-error {{no viable conversion}}
}

struct pointer { int* p; };
impl pointer : shape { int area(const self^) safe override { return 0; } };
void not_send() safe {
  box<dyn shape> ok = box<pointer>(pointer{nullptr});
  box<dyn shape + send> bad = box<pointer>(pointer{nullptr}); // expected-error {{no viable conversion}}
}
void gains_send(box<dyn shape> b) safe {
  box<dyn shape + send> bad = rel b; // expected-error {{no viable conversion}}
}

// Freed with the global operator delete, it must come from the global new.
struct pooled {
  int x;
  static void* operator new(std::size_t n);
  static void operator delete(void* p);
};
impl pooled : shape { int area(const self^) safe override { return self->x; } };
void own_allocation(box<pooled> b) {
  box<dyn shape> bad = rel b; // expected-error {{no viable conversion}}
}

void needs_a_size(box<dyn shape> b) safe {
  auto v = (rel b).into_inner(); // expected-error {{no member named 'into_inner'}}
}
void copies(box<dyn shape> b) safe {
  box<dyn shape> c = cpy b; // expected-error 1+{{}}
}

void builtins(square* s) {
  __dyn_destroy(s); // expected-error {{argument to '__dyn_destroy' must be a pointer to a 'dyn' type (have 'square *')}}
  auto n = __dyn_size(1); // expected-error {{argument to '__dyn_size' must be a pointer to a 'dyn' type (have 'int')}}
}
void builtins_are_unsafe(dyn shape* p) safe {
  __dyn_destroy(p); // expected-error {{unsafe}}
}
