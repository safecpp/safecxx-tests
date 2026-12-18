// Range-based for over a type that implements std2::make_iter: the overload
// of 'iter' follows the range (an lvalue, a const lvalue and '^r' borrow,
// a prvalue is consumed), the loop runs until 'next' returns no
// [[safety::unwrap]] alternative, and the loop variable is the payload.
// Also: conversions to the loop variable, 'auto', break and continue,
// nested loops, a template, a template impl, a class-type item, and
// make_iter taking precedence over begin/end.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

namespace std2 {
template<class T>
choice optional {
  default none,
  [[safety::unwrap]] some(T)
};

interface iterator {
  typename item_type;
  optional<item_type> next(self^) safe;
};

interface make_iter {
  typename iter_type;
  typename iter_mut_type;
  typename into_iter_type;

  iter_type      iter(const self^) safe;
  iter_mut_type  iter(self^) safe;
  into_iter_type iter(self) safe;
};
} // namespace std2

extern "C" void abort();
void check(bool b) safe {
  if (!b)
    unsafe { abort(); }
}

// Counts from 0 to end, tagged with how the range was passed.
struct Count { int tag; int cur; int end; };

impl Count : std2::iterator {
  using item_type = int;
  std2::optional<int> next(self^) safe override {
    if (self->cur == self->end)
      return .none;
    return .some(self->tag * 100 + self->cur++);
  }
};

struct Range {
  int n;
  // Not used: make_iter takes precedence.
  const int *begin() const { return nullptr; }
  const int *end() const { return nullptr; }
};

impl Range : std2::make_iter {
  using iter_type = Count;
  using iter_mut_type = Count;
  using into_iter_type = Count;
  iter_type iter(const self^) safe override { return Count{1, 0, self->n}; }
  iter_mut_type iter(self^) safe override { return Count{2, 0, self->n}; }
  into_iter_type iter(self) safe override { return Count{3, 0, self.n}; }
};

// A template impl whose items are a class type.
struct Point { int x; int y; };

template<class T>
struct Pairs { T first; int n; };

struct PairsIt { Point p; int left; };

impl PairsIt : std2::iterator {
  using item_type = Point;
  std2::optional<Point> next(self^) safe override {
    if (self->left == 0)
      return .none;
    --self->left;
    Point p = self->p;
    ++self->p.x;
    self->p.y += 2;
    return .some(p);
  }
};

template<class T>
impl Pairs<T> : std2::make_iter {
  using iter_type = PairsIt;
  using iter_mut_type = PairsIt;
  using into_iter_type = PairsIt;
  iter_type iter(const self^) safe override {
    return PairsIt{Point{(int)self->first, 0}, self->n};
  }
  iter_mut_type iter(self^) safe override {
    return PairsIt{Point{(int)self->first, 0}, self->n};
  }
  into_iter_type iter(self) safe override {
    return PairsIt{Point{(int)self.first, 0}, self.n};
  }
};

template<class R>
int sum(const R^ r) safe {
  int s = 0;
  for (int x : r)
    s += x;
  return s;
}

int main() safe {
  Range r{3};
  int a = 0;
  for (int x : r)
    a += x;
  check(a == 100 + 101 + 102);

  int b = 0;
  for (int x : ^r)
    b += x;
  check(b == 200 + 201 + 202);

  int c = 0;
  for (int x : Range{3})
    c += x;
  check(c == 300 + 301 + 302);

  const Range cr{2};
  int d = 0;
  for (auto x : cr)
    d += x;
  check(d == 100 + 101);

  // A const borrow range uses iter(const self^).
  check(sum(^const r) == 100 + 101 + 102);

  // A conversion to the loop variable.
  long e = 0;
  for (long x : r)
    e += x;
  check(e == 303);

  // break and continue.
  int f = 0;
  for (int x : Range{10}) {
    if (x == 302)
      continue;
    if (x == 305)
      break;
    f += x;
  }
  check(f == 300 + 301 + 303 + 304);

  // Nested loops.
  int g = 0;
  for (int x : r)
    for (int y : Range{2})
      g += x * 1000 + y;
  check(g == (100 + 101 + 102) * 1000 * 2 + (300 + 301) * 3);

  // Class-type items through a template impl.
  Pairs<short> p{5, 3};
  int h = 0;
  for (Point q : p)
    h += q.x * 10 + q.y;
  check(h == 50 + 0 + 60 + 2 + 70 + 4);

  // An empty range.
  int k = 0;
  for (int x : Range{0})
    k += x + 1;
  check(k == 0);
  return 0;
}
