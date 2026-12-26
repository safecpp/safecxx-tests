// A template argument that comes from a parameter's default has the
// lifetimes of the arguments the default names: in pq<str/l>, the order is
// less<str/l>. One that names a borrow of its own has nothing to take the
// lifetime from, so a member whose type has one is still refused.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T> struct less {
  bool operator()(const self^, const T^ a, const T^ b) safe { return false; }
};
template<class T, class A = less<T>> struct list { T t; };
template<class... Ts> struct pack { int n; };
struct str/(a) { const int^/a p; };

template<class T+, class L = less<T>> struct holds_both { T t; L order; };
template<class T+, class L = less<T>> struct holds_one { T t; };
template<class T+, class C = list<T>, class L = less<C>> struct chained { C c; L order; };
template<class K, class V, class E = list<V>, class O = less<const K*>> struct second { K k; V v; E e; };
template<class T, class D = T> struct same { T t; D d; };
template<class T, class D = pack<T, int, T>> struct twice { T t; D d; };
template<class T, class D = const T^> struct borrows { T t; };
template<class T> struct outer {
  template<class U = less<T>> struct inner { U u; };
};

struct members/(l, m) {
  holds_both<str/l> a;
  holds_one<str/l> b;
  holds_both<const int^/l> c;
  chained<str/l> d;
  second<str/l, const int^/m> e;
  same<str/m> f;
  twice<str/m> g;
  holds_both<int> h;
  borrows<str/l> i; // expected-error {{member 'i' of type 'borrows<str/l>' (aka 'borrows<str>') holds a lifetime that is not named}}
};

// The default's lifetime is the written one, not a free one.
template<class T, class D = T> D second_of(const same<T, D>^ s) safe { return s->d; }
auto wrong/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a { // expected-note {{declare it with the outlives-constraint}}
  same<const int^/b> s { y, y }; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
  return s.d;
}
