// Interfaces, associated types and impls survive a precompiled header: the
// impls are found, a template impl is instantiated and checked, the
// implicit impl template is reused, and methods and defaults can be called;
// range-based for loops through std2::make_iter are read back and built.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/interface.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note \
// RUN:   -Xclang -include-pch -Xclang %t/interface.pch %s

#ifndef HEADER
#define HEADER
#feature on safety

interface IGet {
  typename item_type;
  item_type get(const self^) safe;
  int one(const self^) safe { return 1; }
};

template<class T>
int sum(const T^ t) safe { return t->IGet::get() + t->IGet::one(); }

struct Foo { int x; };
impl Foo : IGet {
  using item_type = int;
  int get(const self^) safe override { return self->x; }
};

template<class T> struct Box { T x; };
template<class T>
impl Box<T> : IGet {
  using item_type = T;
  T get(const self^) safe override { return self->x; }
};

// Range-based for through std2::make_iter, in a function and a template.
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

struct Count { int cur; int end; };
impl Count : std2::iterator {
  using item_type = int;
  std2::optional<int> next(self^) safe override {
    if (self->cur == self->end)
      return .none;
    return .some(self->cur++);
  }
};
struct Upto { int n; };
impl Upto : std2::make_iter {
  using iter_type = Count;
  using iter_mut_type = Count;
  using into_iter_type = Count;
  iter_type iter(const self^) safe override { return Count{0, self->n}; }
  iter_mut_type iter(self^) safe override { return Count{0, self->n}; }
  into_iter_type iter(self) safe override { return Count{0, self.n}; }
};

inline int total(Upto u) safe {
  int s = 0;
  for (int x : u)
    s += x;
  return s;
}

template<class R>
int total_of(const R^ r) safe {
  int s = 0;
  for (int x : r)
    s += x;
  return s;
}

#else
#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

static_assert(impl<Foo, IGet>);
static_assert(impl<Box<short>, IGet>);
static_assert(same<impl<Box<short>, IGet>::item_type, short>);
static_assert(!impl<int, IGet>);

// A new impl of the interface from the PCH.
impl int : IGet {
  using item_type = int;
  int get(const self^) safe override { return *self; }
};
static_assert(impl<int, IGet>);

// Calls through the interface, including a default and a template from the
// PCH.
int calls(Foo f, Box<short> b, int i) safe {
  return f.IGet::get() + b.IGet::one() + impl<int, IGet>::get(^const i) +
         sum(^const f) + sum(^const b);
}

// Loops from the PCH, and one over a range whose impl the PCH declares.
int loops(Upto u) safe {
  int s = total(u) + total_of(^const u);
  for (int x : Upto{3})
    s += x;
  return s;
}

struct Bar {};
impl Bar : IGet {}; // expected-error {{'impl<Bar, IGet>' does not declare associated type 'IGet::item_type'}}

#endif
