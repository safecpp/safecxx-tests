// A call through a base class knows the signature of the function in the base
// class only, so an override can't ask more of the lifetimes than that one does.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety

struct pick_base {
  virtual const int^/static pick/(a)(const int^/a x) const safe = 0;
  virtual auto same/(a)(const int^/a x) const safe -> const int^/a = 0;
  virtual void store/(a, b)(const int^/a^ x, const int^/b y) const safe = 0;
};
struct pick_static : pick_base {
  const int^/static pick(const int^/static x) const safe override { return x; } // expected-error {{'pick' needs '/a' to be '/static', which the function that it overrides does not promise}}
  auto same/(a)(const int^/a x) const safe -> const int^/a override { return x; }
  void store/(a)(const int^/a^ x, const int^/a y) const safe override { *x = y; } // expected-error {{'store' needs '/b' to outlive '/a', which the function that it overrides does not promise}}
};
// One that promises more than it has to is fine.
struct pick_more : pick_base {
  const int^/static pick/(a)(const int^/a x) const safe override { static const int n = 1; return ^const n; }
  const int^/static same/(a)(const int^/a x) const safe override { static const int n = 1; return ^const n; }
  void store/(a, b)(const int^/a^ x, const int^/b y) const safe override {}
};

// The lifetimes of the derived class that the base class doesn't have are
// unknown to the caller.
template<class T> struct source {
  T first;
  source(T a) safe : first(a) {}
  virtual T get() const safe { return first; }
};
template<class T, class U> struct two_sources : source<T> {
  U second;
  two_sources(T a, U b) safe : source<T>(a), second(b) {}
  U get() const safe override { return second; } // expected-error {{'get' needs a lifetime of 'two_sources' to outlive the lifetime of the return value, which the function that it overrides does not promise}}
};
template<class T> struct one_source : source<T> {
  T second;
  one_source(T a, T b) safe : source<T>(a), second(b) {}
  T get() const safe override { return second; }
};
int use_two(int n) safe {
  two_sources<const int^, const int^> s(^const n, ^const n);
  return *s.get();
}
int use_one(int n) safe {
  one_source<const int^> s(^const n, ^const n);
  return *s.get();
}
