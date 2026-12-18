// Templates using each Safe C++ feature, instantiated by all-features-pch.cpp
// with and without a precompiled header.
#feature on safety

using size_t = decltype(sizeof 0);

// self parameters and the mut context
template<class T>
struct Cell {
  T v;
  T get(const self^) safe { return self->v; }
  void set(self^, T x) safe { self->v = x; }
  T take(self) safe { return rel self.v; }
};

template<class T>
T use_cell(T x) safe {
  Cell<T> c { x };
  mut c.set(x);
  T a = c.get();
  return a;
}

// rel / drp / cpy
template<class T>
T relocate(T a, T b) safe {
  T c = rel a;
  drp b;
  T d = cpy c;
  return d;
}

// borrows with lifetimes
template<class T>
auto pick/(a)(const T^/a x, const T^/a y, bool f) safe -> const T^/a {
  return f ? x : y;
}

template<class T>
T read_borrow(T x) safe {
  const T^ r = ^const x;
  return *r;
}

// choice / match
template<class T>
choice Maybe {
  default none,
  some(T),
  pair(T, T)
};

template<class T>
T unwrap_or(Maybe<T> m, T d) safe {
  return match(m) {
    .some(x) => x;
    .pair([x, y]) => x + y;
    _ => d;
  };
}

// tuples
template<class T, class U>
(T, U) swap_tuple((U, T) t) safe {
  return (t.1, t.0);
}

template<class T>
T tuple_sum((T, T, T) t) safe {
  return match(t) {
    [a, b, c] => a + b + c;
  };
}

// arrays, slices and the runtime checks
template<class T, size_t N>
T first([T; N] a) safe {
  return a[0];
}

template<class T>
size_t slice_len(const [T; dyn]^ s) safe {
  return (*s)~length;
}

template<class T>
T slice_at(const [T; dyn]^ s, size_t i) safe {
  return s[i];
}

template<class T>
T slice_unchecked(const [T; dyn]^ s, size_t i) {
  return s[i; unsafe];
}

template<class T>
T quotient(T a, T b) safe {
  return a / b;
}

// interfaces
interface IShow {
  typename out_type;
  out_type show(const self^) safe;
  int twice(const self^) safe { return 2; }
};

template<class T>
impl Cell<T> : IShow {
  using out_type = T;
  T show(const self^) safe override { return self->v; }
};

template<class T>
int show_it(const T^ t) safe {
  return t->IShow::show() + t->IShow::twice();
}

// the unsafe qualifier
template<class T>
T deref_unsafe(T* unsafe p) safe {
  return *p;
}

template<class T>
struct Holder {
  unsafe T t;
};

// safe(B) conditions
template<bool B>
void cond_safe() safe(B) {}

// unsafe blocks
template<class T>
T in_block(T* p) safe {
  unsafe { return *p; }
}

// send / sync traits
template<class T>
constexpr bool is_send_v = T~is_send;
