// As in Circle 226:
//  - a template parameter 'I T', where I is an interface, is a type
//    parameter constrained by 'impl<T, I>' (a substitution failure when T
//    does not implement I), also when I is qualified ('ns::I T');
//  - 'x.ns::I::f()' names the impl of the namespace-qualified interface;
//  - a range-based for whose items are borrows initializes a loop variable
//    of a declared non-borrow type through the borrow ('int x' over
//    'const int^'), while 'auto' keeps the borrow.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe

#feature on safety

namespace std2 {
template<class T+>
choice optional {
  default none,
  [[safety::unwrap]] some(T);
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
}

namespace shapes {
interface Shape {
  int area(const self^) safe;
};
}

struct Sq { int s; };
impl Sq : shapes::Shape {
  int area(const self^) safe override { return self->s * self->s; }
};

struct NotShape { };

template<shapes::Shape T>
int area_of(const T^ t) safe {
  return t.shapes::Shape::area();
}

template<class T>
constexpr bool has_area = requires (const T^ t) { area_of(t); };

static_assert(has_area<Sq>);
static_assert(!has_area<NotShape>);

// Iterates the values of an array, which outlive it.
struct ints/(a) {
  const int* unsafe p;
  const int* unsafe end;
  const int^/a __phantom_data;

  ints(const int* b, const int* e) noexcept : p(b), end(e) { }

  std2::optional<const int^/a> next(self^) noexcept safe {
    if (self->p == self->end) return .none;
    unsafe { return .some(^*self->p++); }
  }
};

impl ints : std2::iterator {
  using item_type = const int^;
  std2::optional<item_type> next(self^) safe override {
    return self.next();
  }
};

impl ints : std2::make_iter {
  using iter_type = ints;
  using iter_mut_type = ints;
  using into_iter_type = ints;
  iter_type      iter(const self^) safe override { return *self; }
  iter_mut_type  iter(self^) safe override { return *self; }
  into_iter_type iter(self) safe override { return self; }
};

template<std2::iterator I>
int count(I it) safe {
  int n = 0;
  for (auto x : it)
    ++n;
  return n;
}

int main() {
  Sq q { 3 };
  if (area_of(^q) != 9)
    return 1;

  int values[] { 1, 2, 3, 4 };
  ints it(values, values + 4);

  int sum = 0;
  for (int x : it)
    sum += x;
  if (sum != 10)
    return 2;

  int sum2 = 0;
  for (auto x : it)
    sum2 += *x;
  if (sum2 != 10)
    return 3;

  if (count(it) != 4)
    return 4;

  auto first = mut it.std2::iterator::next();
  int one = match (first) -> int {
    .some(x) => *x;
    .none => 0;
  };
  if (one != 1)
    return 5;
  return 0;
}
