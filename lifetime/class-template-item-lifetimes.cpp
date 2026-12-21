// The lifetimes a class template's type parameter brings into a member's
// return type are the class's lifetimes for that parameter, also when the
// class has a named lifetime parameter of its own, and also when the type is
// a decltype (the result of calling a function object on an item).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

// A named lifetime as well as I's.
template<class I>
class with_named/(a) {
  I it_;
  const int^/a extra_;
public:
  using item_type = typename impl<I, std2::iterator>::item_type;
  with_named(I it, const int^/a e) safe : it_(rel it), extra_(e) {}
  std2::optional<item_type> next(self^) safe {
    return impl<I, std2::iterator>::next(^self->it_);
  }
};

// A borrow of the iterator, with a named lifetime.
template<class I>
class through/(a) {
  I^/a it_;
public:
  using item_type = typename impl<I, std2::iterator>::item_type;
  explicit through(I^/a it) safe : it_(it) {}
  std2::optional<item_type> next(self^) safe {
    return impl<I, std2::iterator>::next(^*self->it_);
  }
};

const int^ ident(const int^ x) safe { return x; }

// A decltype of a call on an item.
template<class T, class F>
class mapped {
  T t_;
  F f_;
public:
  using result = decltype(std::declval<F&>()(std::declval<T>()));
  mapped(T t, F f) safe : t_(t), f_(f) {}
  result get(self^) safe { return mut self->f_(self->t_); }
};

int use() safe {
  std2::vector<int> v{1, 2, 3};
  int k = 0;
  with_named<std2::slice_iterator<const int>> a(v.iter(), ^const k);
  const int^ x = (mut a.next()).or_panic();

  std2::slice_iterator<const int> it = v.iter();
  const int^ y;
  {
    through<std2::slice_iterator<const int>> b(^it);
    y = (mut b.next()).or_panic();
  }
  int z = 1;
  const int^ w;
  {
    mapped<const int^, const int^(*)(const int^) safe> m(^const z, ident);
    w = mut m.get();
  }
  return *x + *y + *w;
}

// The items still borrow the source.
int source_borrowed() safe {
  std2::vector<int> v{1, 2, 3};
  std2::slice_iterator<const int> it = v.iter(); // expected-note {{shared borrow of 'v' created here}}
  through<std2::slice_iterator<const int>> b(^it);
  const int^ y = (mut b.next()).or_panic();
  mut v.push_back(4); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  return *y; // expected-note {{borrow later used here}}
}
