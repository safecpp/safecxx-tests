// The members of a partial specialization whose argument is a template
// parameter itself keep the lifetimes that the template argument brings, as
// those of the primary template do.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note %s

#feature on safety

template<class T> constexpr bool is_small = sizeof(T) <= 8;

struct holder/(a = static) { const int^/a p; };

template<class T+> class cell { T value; };
template<class T+>
requires(is_small<T>)
class cell<T> {
  T value;
public:
  cell(T v) safe : value(rel v) {}
  T get(const self^) safe { return self->value; }
};

template<class K, class T+> class keyed { T value; };
template<class T+>
class keyed<int, T> {
  T value;
public:
  keyed(T v) safe : value(rel v) {}
  T get(const self^) safe { return self->value; }
};

void use(int) safe;

void reads(int n) safe {
  cell<holder> c(holder{^const n});
  use(*c.get().p);
  keyed<int, holder> k(holder{^const n});
  use(*k.get().p);
}

auto passes/(a)(const int^/a n) safe -> const int^/a {
  cell<holder> c(holder{n});
  return c.get().p;
}

void ends(int n) safe {
  cell<holder> c(holder{^const n});
  n = 1; // expected-error {{cannot write to 'n' while it is borrowed}}
  use(*c.get().p);
}

const int^/static escapes/(a)(const int^/a n) safe {
  keyed<int, const int^> k(n); // expected-error {{lifetime may not live long enough: /a must outlive /static}}
  return k.get();
}

// A constraint 'U : T' in a constructor, with T a parameter of the class,
// bounds what U borrows by the lifetimes of the class.
template<class T+> class sink;
template<class T+>
requires(is_small<T>)
class sink<T> {
  T value;
public:
  template<class U+>
  sink/(where U: T)(U u) safe : value(rel u) {}
  T get(const self^) safe { return self->value; }
};

template<class T+> class wide {
  T value;
public:
  template<class U+>
  wide/(where U: T)(U u) safe : value(rel u) {}
  T get(const self^) safe { return self->value; }
};

template<class T+> class unbounded {
  T value;
public:
  template<class U+>
  unbounded(U u) safe : value(rel u) {} // expected-error {{lifetime may not live long enough}}
};

void constrained(int n) safe {
  sink<const int^> a(^const n);
  wide<const int^> b(^const n);
  n = 1; // expected-error {{cannot write to 'n' while it is borrowed}}
  use(*a.get());
  use(*b.get());
}

void not_constrained(int n) safe {
  unbounded<const int^> c(^const n);
}
