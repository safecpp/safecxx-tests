// A mutable borrow that is reached through a shared borrow gives no right to
// change what it refers to: the shared borrow may have copies, each of which
// would reach the same object. This covers a member that is a mutable borrow,
// a shared borrow of a mutable borrow, an element of a container of mutable
// borrows, the implicit object of a const member function, and a capture of a
// closure whose call operator is const. A closure that changes something
// through a capture is 'mutable' and is called through 'mut'; its parameters
// have lifetimes of their own, so an argument need not outlive the closure
// and cannot be kept in a capture.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2/core.h>

struct H/(a) { std2::vector<int>^/a v; };
struct M/(a) {
  int^/a p;
  void set_const() const safe { *p = 1; } // expected-error {{cannot write to a temporary: it is reached through a shared borrow}}
  void set_shared(const self^) safe { *self->p = 1; } // expected-error {{cannot write to '*self->p': it is reached through a shared borrow}}
  void set(self^) safe { *self->p = 1; }
};

// Without the rule this returns a borrow of an element the push_back freed.
int dangling() safe {
  std2::vector<int> vec{};
  mut vec.push_back(1);
  H h{^mut vec};
  const H^ a = ^const h;
  const H^ b = ^const h;
  const int^ e = ^const (*a->v)[0];
  mut b->v.push_back(2); // expected-error {{cannot mutably borrow '*b->v': it is reached through a shared borrow}}
  return *e;
}

void write(const M^ m) safe {
  *m->p = 1; // expected-error {{cannot write to '*m->p': it is reached through a shared borrow}}
}

void reborrow(const M^ m) safe {
  int^ q = ^mut *m->p; // expected-error {{cannot mutably borrow '*m->p': it is reached through a shared borrow}}
  *q = 1;
}

void borrow_of_borrow(int^ const^ pp) safe {
  **pp = 1; // expected-error {{cannot write to '**pp': it is reached through a shared borrow}}
}

void element(const std2::vector<int^>^ v) safe {
  *v[0] = 1; // expected-error {{cannot write to a temporary: it is reached through a shared borrow}}
}

// Reading through the shared borrow, and changing through a mutable one,
// are both fine.
int allowed(const M^ shared, M^ unique) safe {
  const int^ r = ^const *shared->p;
  *unique->p = 2;
  int^ q = ^mut *unique->p;
  *q = 3;
  mut unique.set();
  return *r + *shared->p;
}

int closure_const() safe {
  int x = 0;
  auto n = [k = ^mut x]() safe { *k += 1; }; // expected-error {{cannot write to '*k': it is reached through a shared borrow}}
  n();
  return x;
}

int closure_mutable() safe {
  int total = 0;
  auto add = [t = ^mut total](const int^ key) mutable safe { *t += *key; };
  {
    int k = 1;
    mut add(^const k);
  }
  int k2 = 2;
  mut add(^const k2);
  return total;
}

template<class F> void each(F f) safe {
  int k = 1;
  mut f(^const k);
}

int closure_mutable_generic() safe {
  int total = 0;
  each([t = ^mut total](const int^ key) mutable safe { *t += *key; });
  return total;
}

int closure_keeps_argument() safe {
  int a = 0;
  auto f = [t = ^const a](const int^ key) mutable safe {
    t = key; // expected-error {{lifetime may not live long enough}}
    return *t;
  };
  return mut f(^const a);
}
