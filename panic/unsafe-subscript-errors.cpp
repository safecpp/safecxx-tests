// An unsafe subscript of a class needs 'std2::no_runtime_check'. Outside the
// safety feature, 'unsafe' in a subscript is an ordinary identifier.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

using size_t = decltype(sizeof 0);

int legacy(int* p, size_t i) {
  return p[i; unsafe]; // expected-error {{expected ']'}} expected-note {{to match this '['}} expected-error {{use of undeclared identifier 'unsafe'}}
}

#feature on safety

struct Vec {
  int& operator[](size_t i); // expected-note {{candidate function not viable: requires single argument 'i', but 2 arguments were provided}}
};

namespace other {
struct no_runtime_check {};
}

int vec(Vec v, size_t i) {
  return v[i; unsafe]; // expected-error {{unsafe subscript of class type 'Vec' requires 'std2::no_runtime_check' to be defined}}
}

namespace std2 {
struct no_runtime_check;
}

int incomplete(Vec v, size_t i) {
  return v[i; unsafe]; // expected-error {{unsafe subscript of class type 'Vec' requires 'std2::no_runtime_check' to be defined}}
}

namespace std2 {
struct no_runtime_check {};
}

int no_overload(Vec v, size_t i) {
  return v[i; unsafe]; // expected-error {{no viable overloaded operator[] for type 'Vec'}}
}
