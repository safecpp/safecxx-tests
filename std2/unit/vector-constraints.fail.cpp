// Calls std2::vector rejects by its constraints and by the safe context:
// copying elements that can't be copied, a predicate that is not safe,
// mutation without `mut` or through a shared borrow, and reading through
// the raw pointer outside unsafe code. Only the errors are checked; the
// notes that explain each one name lines of std2.h.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

// A mutable borrow can't be copied, so neither can a vector of them.
void copy_of_uncopyable(const std2::vector<int^>^ v, int^ r) safe {
  std2::vector<int^> c = cpy *v; // expected-error {{no matching constructor for initialization of 'std2::vector<int ^>'}}
  std2::vector<int^> w { };
  mut w.resize(3, r); // expected-error {{invalid reference to function 'resize': constraints not satisfied}}
  mut w.append_range(v.slice()); // expected-error {{invalid reference to function 'append_range': constraints not satisfied}}
  mut w.insert_range(0, v.slice()); // expected-error {{invalid reference to function 'insert_range': constraints not satisfied}}
}

void implicit_copy(const std2::vector<int>^ v) safe {
  std2::vector<int> c = *v; // expected-error {{implicit copy from an lvalue of type 'std2::vector<int>' is not allowed; write 'cpy' to}}
}

bool odd(const int^ x) { return *x % 2 != 0; }

void predicate_not_safe() safe {
  std2::vector<int> v { 1, 2 };
  mut v.retain(odd); // expected-error {{no matching member function for call to 'retain'}}
  mut v.retain([](const int^ x) { return true; }); // expected-error {{no matching member function for call to 'retain'}}
}

void mutation_without_mut() safe {
  std2::vector<int> v { };
  v.push_back(1); // expected-error {{calling non-const member function 'push_back' requires the object in the mutable context; write 'mut' before the expression}}
  v.clear(); // expected-error {{calling non-const member function 'clear' requires the object in the mutable context; write 'mut' before the expression}}
}

void mutation_through_shared_borrow(const std2::vector<int>^ v) safe {
  mut v.push_back(1); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const}}
}

int raw_pointer(const std2::vector<int>^ v) safe {
  return *v.data(); // expected-error {{dereferencing a pointer is unsafe in a safe context}}
}
