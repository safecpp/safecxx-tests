// A class nested in a class template specialization has, after its own
// lifetime parameters, those its enclosing specializations invent for their
// template arguments, because its members can name their template
// parameters: in outer<const int^>::inner, a T* member carries the lifetime
// of outer's T, not inner's own /a. Named inside outer, inner's inherited
// lifetimes are outer's own, so a value read through an inner has the
// lifetime of outer's T.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

template<class T+>
struct outer {
  T t_;

  struct inner/(a) {
    T* p_;
    const outer^/a o_;
    inner(T* p, const outer^/a o) safe : p_(p), o_(o) { }
    T read(const self^) safe { unsafe { return *self->p_; } }
  };

  // A view that holds a borrow of a T.
  struct view/(a) {
    const T^/a p_;
    T get(const self^) safe { return *self->p_; }
  };

  inner get(const self^) safe {
    unsafe { return inner{ const_cast<T*>(addr self->t_), self }; }
  }
  view look(const self^) safe { return view{ ^self->t_ }; }
};

// The nested classes instantiate with a T that has a lifetime.
int nested_of_borrow() safe {
  int x = 1;
  outer<const int^> o { ^x };
  auto i = o.get();
  auto v = o.look();
  return *i.read() + *v.get();
}

// And with a T that has none.
int nested_of_int() safe {
  outer<int> o { 3 };
  return o.get().read() + o.look().get();
}

// What a view reads has the lifetime of outer's T: here y's.
int read_outlives_value() safe {
  int x = 1;
  const int^ r = ^x;
  {
    int y = 2;
    outer<const int^> o { ^y };
    r = o.look().get();
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *r;
}

// Two enclosing specializations: the innermost class has both of their
// invented lifetimes.
template<class U+>
struct twice {
  template<class T+>
  struct mid {
    U u_;
    T t_;
    struct leaf/(a) {
      const U^/a u_;
      const T^/a t_;
      U first(const self^) safe { return *self->u_; }
      T second(const self^) safe { return *self->t_; }
    };
    leaf get(const self^) safe { return leaf{ ^self->u_, ^self->t_ }; }
  };
};

int two_levels() safe {
  int x = 1;
  int y = 2;
  twice<const int^>::mid<const int^> m { ^x, ^y };
  auto l = m.get();
  return *l.first() + *l.second();
}

int two_levels_dangling() safe {
  int x = 1;
  const int^ r = ^x;
  {
    int y = 2;
    twice<const int^>::mid<const int^> m { ^x, ^y };
    r = m.get().second();
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *r;
}
