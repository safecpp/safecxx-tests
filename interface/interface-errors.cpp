// Errors in interfaces and impls.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

interface I { // expected-note 2 {{interface 'I' declared here}}
  typename T1; // expected-note 2 {{'I::T1' declared here}}
  int f(const self^) safe; // expected-note 2 {{'I::f' declared here}}
  int g(const self^) safe; // expected-note {{'I::g' declared here}}
};

struct A {};
impl A : I { // expected-error {{'impl<A, I>' does not declare associated type 'I::T1'}}
  int f(const self^) safe { return 1; }
};

struct B {};
impl B : I {
  using T1 = int;
  int f(const self^) safe override { return 1; }
  int g(const self^) safe override { return 1; }
  int h(const self^) safe override { return 1; } // expected-error {{'impl<B, I>::h' is marked 'override' but does not implement a method of interface 'I'}}
};

struct C {};
impl C : I { // expected-error {{'impl<C, I>' does not implement 'I::g'}}
  using T1 = int;
  int f(const self^) safe { return 1; } // expected-error {{'impl<C, I>::f' implements 'I::f' and must be marked 'override'}}
};

// A different signature doesn't implement the method.
struct D {};
impl D : I { // expected-error {{'impl<D, I>' does not implement 'I::f'}}
  using T1 = int;
  long f(const self^) safe override { return 1; } // expected-error {{'impl<D, I>::f' is marked 'override' but does not implement a method of interface 'I'}}
  int g(const self^) safe override { return 1; }
};

struct NotI {};
impl C : NotI {}; // expected-error {{'NotI' is not an interface}}
impl C : Nothing {}; // expected-error {{use of undeclared identifier 'Nothing'}}

struct Base {};
interface Bad : Base { // expected-error {{an interface cannot have base classes}}
  int x; // expected-error {{an interface can only declare associated types and member functions}}
  static int y; // expected-error {{an interface can only declare associated types and member functions}}
};

template<class T>
interface Templ {}; // expected-error {{interface templates are not supported yet}}

// A template impl is checked when it is instantiated.
template<class T> struct Wrap {};
template<class T>
impl Wrap<T> : I { // expected-error {{'impl<Wrap<int>, I>' does not declare associated type 'I::T1'}}
};
static_assert(impl<Wrap<int>, I>); // expected-note {{in instantiation of template class 'impl<Wrap<int>, I>' requested here}}
