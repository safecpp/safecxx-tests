// -Wsafecxx-rust-portability: constructs with no Rust equivalent
// (RUST_MAPPING.md, "C++ features with no Rust equivalent"), reported where
// '#feature on safety' is in effect. Off by default.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Wsafecxx-rust-portability -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=off %s

// off-no-diagnostics

// Outside the feature, nothing is reported.
struct LegacyBase {};
struct LegacyDerived : LegacyBase {};
void legacy_overload(int);
void legacy_overload(double);

#feature on safety

struct Base {};
struct Derived : Base {}; // expected-warning {{a base class has no Rust equivalent; use an interface and composition}}

struct Shape {
  virtual int area() const; // expected-warning {{a virtual function has no Rust equivalent}}
};

void over(int x) safe;    // expected-warning {{an overloaded function has no Rust equivalent; give each overload its own name}}
void over(double x) safe; // expected-warning {{an overloaded function has no Rust equivalent}}
void over(int x) safe;    // a redeclaration, not another overload

void with_default(int x = 0) safe; // expected-warning {{a default argument has no Rust equivalent}}

struct Meters {
  int v;
  Meters(int v) safe : v(v) {} // expected-warning {{an implicit converting constructor has no Rust equivalent; make it 'explicit'}}
  explicit Meters(double d) safe : v(0) {}
  operator int() const; // expected-warning {{an implicit conversion operator has no Rust equivalent}}
  explicit operator bool() const;
};

int throws(int x) {
  if (x)
    throw 1; // expected-warning {{a throw expression has no Rust equivalent; return 'std2::expected' or panic}}
  try {      // expected-warning {{a try statement has no Rust equivalent}}
  } catch (...) {
  }
  return 0;
}

void takes_ref(int& x) safe; // expected-warning {{a C++ reference in a function signature has no Rust equivalent; use a borrow}}
void takes_borrow(int^ x) safe;

template<class T>
T add(T a, T b) { return a + b; } // expected-warning {{a template whose type parameters have no interface constraints has no Rust equivalent}}

template<class T>
T pass_through(T a) { return a; }

int jumps(int x) {
again:
  if (x-- > 0)
    goto again; // expected-warning {{a goto statement has no Rust equivalent}}
  return x;
}

class Secret {
  friend void peek(Secret s); // expected-warning {{a friend declaration has no Rust equivalent}}
  mutable int cache;          // expected-warning {{a 'mutable' member has no Rust equivalent}}
};

int counter = 0;     // expected-warning {{a mutable global variable has no Rust equivalent}}
const int limit = 3;
constexpr int max = 4;

int next() {
  static int n = 0; // expected-warning {{a mutable static local variable has no Rust equivalent}}
  return ++n;
}

union Bits { int i; float f; }; // expected-warning {{a union has no Rust equivalent; use a 'choice'}}

choice Shape2 {
  circle(int),
  square(int),
};

template<class... Ts>
void variadic(Ts... ts) {} // expected-warning {{a variadic template has no Rust equivalent}}

// Interfaces and impls are the dialect's traits.
interface IArea {
  int area(const self^) safe;
};
struct Square { int w; };
impl Square : IArea {
  int area(const self^) safe override { return self->w * self->w; }
};
