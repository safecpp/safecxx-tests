// Calls through interfaces: 'x.I::f()', 'p->I::f()' through a borrow,
// 'impl<T, I>::f(x)', default methods (and a default calling the impl's
// method through 'self'), calls in templates, template impls, impls of a
// builtin type, and a method that mutates its object.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

interface IShape {
  typename value_type;
  value_type area(const self^) safe;
  int sides(const self^) safe { return 0; }
  // A default that calls the impl's method.
  value_type twice(const self^) safe { return self.area() + self.area(); }
};

struct Square { int w; };
struct Circle { int r; };

impl Square : IShape {
  using value_type = int;
  int area(const self^) safe override { return self->w * self->w; }
  int sides(const self^) safe override { return 4; }
};

impl Circle : IShape {
  using value_type = int;
  int area(const self^) safe override { return 3 * self->r * self->r; }
};

template<class T>
struct Box { T x; };

template<class T>
impl Box<T> : IShape {
  using value_type = T;
  T area(const self^) safe override { return self->x; }
};

impl int : IShape {
  using value_type = int;
  int area(const self^) safe override { return *self; }
};

interface ICounter {
  void bump(self^) safe;
  int get(const self^) safe;
};

struct Counter { int n; };

impl Counter : ICounter {
  void bump(self^) safe override { self->n = self->n + 1; }
  int get(const self^) safe override { return self->n; }
};

template<class T>
typename impl<T, IShape>::value_type total(const T^ t) safe {
  return t->IShape::area() + impl<T, IShape>::twice(t) + t.IShape::sides();
}

int check() safe {
  Square s { 3 };
  Circle c { 2 };
  if (s.IShape::area() != 9) return 1;
  if (c.IShape::area() != 12) return 2;
  const Square^ p = ^const s;
  if (p->IShape::area() != 9) return 3;
  if (p.IShape::sides() != 4) return 4;
  if (impl<Circle, IShape>::area(^const c) != 12) return 5;
  // Defaults.
  if (c.IShape::sides() != 0) return 6;
  if (s.IShape::twice() != 18) return 7;
  if (impl<Circle, IShape>::twice(^const c) != 24) return 8;
  // Templates.
  if (total(^const s) != 9 + 18 + 4) return 9;
  Box<long> b { 5 };
  if (b.IShape::area() != 5) return 10;
  if (total(^const b) != 5 + 10 + 0) return 11;
  int i = 7;
  if (i.IShape::area() != 7) return 12;
  if (total(^const i) != 7 + 14 + 0) return 13;
  // A method that mutates its object.
  Counter k { 0 };
  mut k.ICounter::bump();
  mut k.ICounter::bump();
  if (k.ICounter::get() != 2) return 14;
  return 0;
}

int main() { return check(); }
