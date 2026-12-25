// std2::rc<dyn I> and std2::arc<dyn I>: conversions that keep the counts,
// calls, weak references that outlive the object, get_mut, over-aligned
// objects, objects that hold borrows, send and sync, and another thread
// dropping the last owner.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t

#include "Inputs/check.h"

#feature on safety

using std2::arc;
using std2::rc;
using std2::string;
using std2::vector;

int live = 0;

interface shape {
  int area(const self^) safe;
  void grow(self^, int by) safe;
};

struct square { int side; };
impl square : shape {
  int area(const self^) safe override { return self->side * self->side; }
  void grow(self^, int by) safe override { self->side += by; }
};

struct counted {
  string name;
  explicit counted(string n) safe : name(rel n) { unsafe { live += 1; } }
  ~counted() safe { unsafe { live -= 1; } }
};
impl counted : shape {
  int area(const self^) safe override { return static_cast<int>(self->name.size()); }
  void grow(self^, int by) safe override {
    for (int i : by) mut self->name.append(std2::string_view("x"));
  }
};

struct alignas(128) wide { int n; };
impl wide : shape {
  int area(const self^) safe override { return self->n; }
  void grow(self^, int by) safe override { self->n += by; }
};

// Smaller than a count, so that padding separates the object from them.
struct tiny { char c; };
impl tiny : shape {
  int area(const self^) safe override { return self->c; }
  void grow(self^, int by) safe override { self->c = 'z'; }
};

template<template<class T+> class P>
void sharing() safe {
  P<counted> first(counted(string("four")));
  P<dyn shape> a = cpy first;
  CHECK_EQ(first.strong_count(), 2u);
  CHECK_EQ(a.strong_count(), 2u);
  CHECK_EQ(a->area(), 4);
  {
    P<dyn shape> b = cpy a;
    CHECK(a.ptr_eq(b));
    CHECK_EQ(first.strong_count(), 3u);
    CHECK_EQ((*b).area(), 4);
  }
  CHECK_EQ(a.strong_count(), 2u);
  drp first;
  CHECK_EQ(a.strong_count(), 1u);
  unsafe { CHECK_EQ(live, 1); }
  drp a;
  unsafe { CHECK_EQ(live, 0); }
}

template<template<class T+> class P, class T>
void one(T value, int area, int grown) safe {
  P<dyn shape> a(rel value);
  CHECK_EQ(a->area(), area);
  {
    dyn shape^ s = (mut a.get_mut()).expect("not shared");
    mut s->grow(1);
  }
  CHECK_EQ(a->area(), grown);
  P<dyn shape> b = cpy a;
  CHECK((mut a.get_mut()).is_none());
}

template<template<class T+> class P>
void weak_references() safe {
  typename P<dyn shape>::weak w = P<dyn shape>(wide{1}).downgrade();
  CHECK(w.upgrade().is_none());
  {
    P<counted> c(counted(string("abc")));
    typename P<counted>::weak old = c.downgrade();
    P<dyn shape> a = rel c;
    CHECK_EQ(a.weak_count(), 1u);
    w = a.downgrade();
    CHECK_EQ(a.weak_count(), 2u);
    CHECK_EQ((*w.upgrade().expect("alive")).area(), 3);
    CHECK_EQ(old.upgrade().expect("alive")->name.size(), 3u);
    CHECK((mut a.get_mut()).is_none());
  }
  unsafe { CHECK_EQ(live, 0); }
  CHECK(w.upgrade().is_none());
}

template<template<class T+> class P>
void all() safe {
  sharing<P>();
  one<P>(square{3}, 9, 16);
  one<P>(counted(string("ab")), 2, 3);
  one<P>(wide{5}, 5, 6);
  one<P>(tiny{'a'}, 'a', 'z');
  weak_references<P>();
  vector<P<dyn shape>> many{};
  mut many.push_back(P<square>(square{2}));
  mut many.push_back(P<counted>(counted(string("abcde"))));
  mut many.push_back(cpy many[1]);
  int sum = 0;
  for (const P<dyn shape>^ s : many.slice()) sum += (*s)->area();
  CHECK_EQ(sum, 14);
}

struct view/(a) { const int^/a p; };
impl view : shape {
  int area(const self^) safe override { return *self->p; }
  void grow(self^, int by) safe override {}
};
void holds_a_borrow() safe {
  int n = 8;
  rc<dyn shape> r = rc<view>(view{^const n});
  arc<dyn shape> a = arc<view>(view{^const n});
  CHECK_EQ(r->area() + a->area(), 16);
}

void forwarded() safe {
  rc<dyn std2::display> r = rc<int>(42);
  arc<dyn std2::display> a = arc<string>(string("text"));
  CHECK(std2::format("{} {}", r, a) == std2::string_view("42 text"));
}

void markers() safe {
  static_assert(arc<dyn shape + send + sync>~is_send);
  static_assert(arc<dyn shape + send + sync>~is_sync);
  static_assert(!arc<dyn shape + send>~is_send);
  static_assert(!arc<dyn shape>~is_send);
  static_assert(!rc<dyn shape + send + sync>~is_send);
  arc<dyn shape + send + sync> s = arc<square>(square{3});
  arc<dyn shape> plain = cpy s;
  CHECK_EQ(plain->area(), 9);
  CHECK_EQ(s.strong_count(), 2u);
}

int area_of(arc<dyn shape + send + sync> s) safe { return s->area(); }
void threads() safe {
  arc<dyn shape + send + sync> s(square{4});
  auto t = std2::thread::spawn(area_of, cpy s);
  drp s;
  CHECK_EQ((rel t).join(), 16);
}

int main() {
  all<rc>();
  all<arc>();
  holds_a_borrow();
  forwarded();
  markers();
  threads();
  CHECK_EQ(live, 0);
}
