// Errors with interface templates. The interface is printed as it is written,
// 'from<int>'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T>
interface from { // expected-note {{'from' has been explicitly marked deleted here}} expected-note {{template is declared here}} expected-note {{interface 'from<int>' declared here}}
  static self_type from(T value) safe; // expected-note 2 {{'from<int>::from' declared here}}
};
template<class T> struct plain { };

struct A { };
impl A : from<int> { // expected-error {{'impl<A, from<int>>' does not implement 'from<int>::from'}}
};

struct B { };
impl B : from<int> { // expected-error {{'impl<B, from<int>>' does not implement 'from<int>::from'}}
  static B from(long v) safe override { return B{}; } // expected-error {{'impl<B, from<int>>::from' is marked 'override' but does not implement a method of interface 'from<int>'}}
};

struct C { };
impl C : from { }; // expected-error {{use of class template 'from' requires template arguments}}
impl C : plain<int> { }; // expected-error {{'plain<int>' is not an interface}}

C c = impl<C, from<int>>::from(1); // expected-error {{'C' does not implement interface 'from<int>'}}

template<class T, from<T> U> void f(T, U) safe; // expected-note {{candidate template ignored: constraints not satisfied [with T = int, U = C]}} expected-note {{because 'impl<C, from<int>>' evaluated to false}}
void g() { f(1, C{ }); } // expected-error {{no matching function for call to 'f'}}

// The class of an interface template has no objects.
from<int> x; // expected-error {{call to deleted constructor of 'from<int>'}}

template<>
interface from<char> { }; // expected-error {{an interface template cannot be specialized or instantiated explicitly}}

template<>
interface other { }; // expected-error {{an interface template cannot be specialized or instantiated explicitly}}
