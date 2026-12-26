// The type of a 'dyn' object doesn't keep the lifetimes of the arguments of its
// interface, so an interface can't be used with one if they hold any.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety

template<class T> interface source { T last(const self^) safe; };
template<class T> struct store { T v; };
template<class T> impl store<T> : source<T> {
  T last(const self^) safe override { return cpy self->v; }
};

int number() safe {
  store<int> s{1};
  const dyn source<int>^ d = ^const s;
  return d.source<int>::last();
}
int borrowed() safe {
  int g = 0;
  const int^ r = ^const g;
  {
    int y = 1;
    store<const int^> s{^const y};
    const dyn source<const int^>^ d = ^const s; // expected-error {{interface 'source<const int ^>' can't be used with 'dyn': a 'dyn' type doesn't keep the lifetimes of its argument 'const int ^'}}
    r = d.source<const int^>::last();
  }
  return *r;
}
