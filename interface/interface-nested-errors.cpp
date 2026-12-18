// Errors with an interface declared in a class template: an impl that
// leaves a method out or gives it the wrong signature for that
// specialization, a use of an impl that does not exist, and a member of the
// class that is not an interface.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T>
struct from {
  interface conv {
    static self_type from(T value) safe; // expected-note 2 {{'conv::from' declared here}}
  };
  struct plain { };
};

struct A { };
impl A : from<int>::conv { // expected-error {{'impl<A, from<int>::conv>' does not implement 'conv::from'}}
};

struct B { };
impl B : from<int>::conv { // expected-error {{'impl<B, from<int>::conv>' does not implement 'conv::from'}}
  static B from(long v) safe override { return B{}; } // expected-error {{'impl<B, from<int>::conv>::from' is marked 'override' but does not implement a method of interface 'conv'}} expected-note@-12 {{interface 'conv' declared here}}
};

struct C { };
impl C : from<int>::plain { // expected-error {{'plain' is not an interface}}
};

struct D { };
D d = impl<D, from<int>::conv>::from(1); // expected-error {{'D' does not implement interface 'conv'}}
