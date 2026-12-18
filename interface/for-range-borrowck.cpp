// Borrow checking through a range-based for over a std2::make_iter type:
// the iterator keeps the range borrowed for the whole loop, so mutating the
// range in the body is an error (and reading it, when the loop borrows it
// mutably through '^v'), while mutating it after the loop, or while looping
// over a temporary, is not.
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

  iter_type      iter(const self^) safe;
  iter_mut_type  iter(self^) safe;
  into_iter_type iter(self) safe;
};
} // namespace std2

struct Vec {
  int data[4];
  int n;
  void push(self^, int x) safe {
    if (self->n < 4)
      self->data[self->n++; unsafe] = x;
  }
};

struct VecIt/(a) {
  const Vec^/a v;
  int i;
};

impl VecIt : std2::iterator {
  using item_type = int;
  std2::optional<int> next(self^) safe override {
    if (self->i == self->v->n)
      return .none;
    return .some(self->v->data[self->i++; unsafe]);
  }
};

struct OwnIt {
  Vec v;
  int i;
};

impl OwnIt : std2::iterator {
  using item_type = int;
  std2::optional<int> next(self^) safe override {
    if (self->i == self->v.n)
      return .none;
    return .some(self->v.data[self->i++; unsafe]);
  }
};

impl Vec : std2::make_iter {
  using iter_type = VecIt;
  using iter_mut_type = VecIt;
  using into_iter_type = OwnIt;
  iter_type iter(const self^) safe override { return VecIt{self, 0}; }
  iter_mut_type iter(self^) safe override { return VecIt{self, 0}; }
  into_iter_type iter(self) safe override { return OwnIt{rel self, 0}; }
};

void after(Vec v) safe {
  int s = 0;
  for (int x : v)
    s += x;
  mut v.push(s);
}

void during(Vec v) safe {
  // expected-note@+2 {{shared borrow of 'v' created here}}
  // expected-note@+1 {{borrow later used here, through '__iter1'}}
  for (int x : v) {
    mut v.push(x); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  }
}

// Through '^v' the loop holds a mutable borrow.
void during_mut(Vec v) safe {
  // expected-note@+2 {{mutable borrow of 'v' created here}}
  // expected-note@+1 {{borrow later used here, through '__iter1'}}
  for (int x : ^v) {
    int n = v.n; // expected-error {{cannot read 'v.n' while it is mutably borrowed}}
    (void)n;
  }
}

// A temporary range is moved into the iterator; nothing stays borrowed.
void consumed(Vec v) safe {
  for (int x : Vec{{1, 2, 3, 4}, 4})
    mut v.push(x);
}
