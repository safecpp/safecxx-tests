// A class with two lifetime parameters of the same type keeps them apart
// when it is built: a braced initializer flows each initializer into its own
// field's lifetimes, a constructor call binds each argument to the lifetime
// its parameter names, and a choice's payload keeps its positions through
// construction and `match`. Swapping the two is still an error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class A, class B> struct pr { A first; B second; };
template<class A, class B> struct pc {
  A first; B second;
  pc(A a, B b) safe : first(rel a), second(rel b) {}
};
template<class T> choice opt { default none, some(T); };

template<class A, class B> pr<A, B> make_pr(A a, B b) safe { return pr<A, B>{rel a, rel b}; }
template<class A, class B> pc<A, B> make_pc(A a, B b) safe { return pc<A, B>(rel a, rel b); }
template<class T> opt<T> make_opt(T t) safe { return .some(rel t); }
template<class T> T take(opt<T> o, T fallback) safe {
  return match (rel o) -> T {
    .some(t) => rel t;
    .none => rel fallback;
  };
}

auto agg_ok/(a, b)(const int^/a x, const int^/b y) safe -> pr<const int^/a, const int^/b> {
  return pr<const int^/a, const int^/b>{x, y};
}
auto ctor_ok/(a, b)(const int^/a x, const int^/b y) safe -> pc<const int^/a, const int^/b> {
  return pc<const int^/a, const int^/b>(x, y);
}
auto choice_ok/(a, b)(pr<const int^/a, const int^/b> p) safe -> opt<pr<const int^/a, const int^/b>> {
  return .some(rel p);
}
auto match_ok/(a, b)(opt<pr<const int^/a, const int^/b>> o, pr<const int^/a, const int^/b> d) safe -> pr<const int^/a, const int^/b> {
  return match (rel o) -> pr<const int^/a, const int^/b> {
    .some(t) => rel t;
    .none => rel d;
  };
}

auto agg_swapped/(a, b)(const int^/a x, const int^/b y) safe -> pr<const int^/a, const int^/b> {
  return pr<const int^/a, const int^/b>{y, x}; // expected-error {{/a must outlive /b}} expected-error {{/b must outlive /a}} expected-note@-1 2 {{declare it with the outlives-constraint}}
}
auto ctor_swapped/(a, b)(const int^/a x, const int^/b y) safe -> pc<const int^/a, const int^/b> {
  return pc<const int^/a, const int^/b>(y, x); // expected-error {{/a must outlive /b}} expected-error {{/b must outlive /a}} expected-note@-1 2 {{declare it with the outlives-constraint}}
}
auto choice_swapped/(a, b)(pr<const int^/b, const int^/a> p) safe -> opt<pr<const int^/a, const int^/b>> {
  return .some(rel p); // expected-error {{/a must outlive /b}} expected-error {{/b must outlive /a}} expected-note@-1 2 {{declare it with the outlives-constraint}}
}
auto match_swapped/(a, b)(opt<pr<const int^/b, const int^/a>> o, pr<const int^/a, const int^/b> d) safe -> pr<const int^/a, const int^/b> {
  return match (rel o) -> pr<const int^/a, const int^/b> { // expected-error {{/a must outlive /b}} expected-error {{/b must outlive /a}} expected-note@-1 2 {{declare it with the outlives-constraint}}
    .some(t) => rel t;
    .none => rel d;
  };
}

// The second field is free once only the first is in use.
int separate() safe {
  int x = 1;
  const int^ kept;
  {
    int y = 2;
    auto a = make_pr(^const x, ^const y);
    auto b = make_pc(^const x, ^const y);
    auto c = take(make_opt(cpy a), cpy a);
    kept = c.first;
    (void)b;
  }
  return *kept;
}

// The first field's borrow still ends with what it borrows.
int dangling() safe {
  int x = 1;
  const int^ kept;
  {
    int y = 2;
    auto a = make_pc(^const x, ^const y); // expected-note {{created here}}
    kept = a.second;
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *kept; // expected-note {{borrow later used here}}
}
