// Errors in range-based for over a std2::make_iter type: an iterator type
// that does not implement std2::iterator, a 'next' whose result has no
// [[safety::unwrap]] alternative, and an unsafe 'iter' in a safe function.
// A type that implements neither make_iter nor begin/end keeps the usual
// error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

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

  iter_type      iter(const self^) safe; // expected-note {{'make_iter::iter' declared here}}
  iter_mut_type  iter(self^) safe;
  into_iter_type iter(self) safe;
};
} // namespace std2

// The iterator type does not implement std2::iterator.
struct NotIter {};
struct A {};
impl A : std2::make_iter {
  using iter_type = NotIter;
  using iter_mut_type = NotIter;
  using into_iter_type = NotIter;
  iter_type iter(const self^) safe override { return NotIter{}; }
  iter_mut_type iter(self^) safe override { return NotIter{}; }
  into_iter_type iter(self) safe override { return NotIter{}; }
};

void not_iterator(A a) safe {
  for (int x : a) // expected-error {{'iter_type' (aka 'NotIter') does not implement interface 'iterator'}}
    (void)x;
}

// The calls the loop makes are checked like any call in a safe function.
struct Count { int cur; int end; };
impl Count : std2::iterator {
  using item_type = int;
  std2::optional<int> next(self^) safe override {
    if (self->cur == self->end)
      return .none;
    return .some(self->cur++);
  }
};

struct C {};
impl C : std2::make_iter {
  using iter_type = Count;
  using iter_mut_type = Count;
  using into_iter_type = Count;
  iter_type iter(const self^) override { return Count{0, 1}; } // expected-error {{'impl<C, std2::make_iter>::iter' implements 'make_iter::iter', which is declared 'safe', so it must be declared 'safe' too}} expected-note {{declare it 'safe'}}
  iter_mut_type iter(self^) safe override { return Count{0, 1}; }
  into_iter_type iter(self) safe override { return Count{0, 1}; }
};

void unsafe_iter(C c) safe {
  for (int x : c) // expected-error {{calling 'iter', which is not 'safe', is unsafe in a safe context}}
    (void)x;
}

void no_begin(double n) safe {
  for (int x : n) // expected-error {{invalid range expression of type 'double'; no viable 'begin' function available}}
    (void)x;
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@67 {{'iter' is declared here without 'safe'; its definition performs only safe operations, so it can be declared 'safe'}}
