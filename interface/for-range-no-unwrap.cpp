// Range-based for over a std2::make_iter type needs std2::iterator, and a
// result of 'next' with a [[safety::unwrap]] alternative.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DNO_ITERATOR %s

#feature on safety

namespace std2 {
template<class T>
choice optional {
  default none,
  some(T)
};

#ifndef NO_ITERATOR
interface iterator {
  typename item_type;
  optional<item_type> next(self^) safe;
};
#endif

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

#ifndef NO_ITERATOR
impl Count : std2::iterator {
  using item_type = int;
  std2::optional<int> next(self^) safe override {
    if (self->cur == self->end)
      return .none;
    return .some(self->cur++);
  }
};
#endif

struct R {};
impl R : std2::make_iter {
  using iter_type = Count;
  using iter_mut_type = Count;
  using into_iter_type = Count;
  iter_type iter(const self^) safe override { return Count{0, 1}; }
  iter_mut_type iter(self^) safe override { return Count{0, 1}; }
  into_iter_type iter(self) safe override { return Count{0, 1}; }
};

void f(R r) safe {
#ifdef NO_ITERATOR
  for (int x : r) // expected-error {{range-based for over 'R' needs interface 'std2::iterator', which is not declared}}
    (void)x;
#else
  for (int x : r) // expected-error {{range-based for over 'R': the iterator's 'next' returns 'std2::optional<int>', which is not a choice type with a [[safety::unwrap]] alternative that has a payload}}
    (void)x;
#endif
}
