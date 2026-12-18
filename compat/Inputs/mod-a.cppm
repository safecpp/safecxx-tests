module;
#feature on safety
export module a;

using size_t = decltype(sizeof 0);

export (int, double) make_pair_a(int i, double d) safe { return (i, d); }

export template<class T, class U>
(U, T) swap((T, U) t) safe { return (t.1, t.0); }

export [int; 2] make_array_a() safe { return [int; 2] {1, 2}; }

export template<class T>
T at(const [T; dyn]^ s, size_t i) safe { return s[i]; }

export template<class T>
choice Maybe {
  default none,
  some(T)
};

export template<class T>
T unwrap_or(Maybe<T> m, T d) safe {
  return match(m) {
    .some(x) => x;
    _ => d;
  };
}

export template<class T>
T deref(T* unsafe p) safe { return *p; }

export interface IShow {
  int show(const self^) safe;
  int twice(const self^) safe { return 2; }
};

export struct Foo { int x; };

export impl Foo : IShow {
  int show(const self^) safe override { return self->x; }
};

export template<class T>
int show_it(const T^ t) safe { return t->IShow::show() + t->IShow::twice(); }
