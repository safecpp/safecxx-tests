// Calling a mutating member function on a const vector is rejected, at
// each call.
//
// Rust's immutable binding becomes a const vector. rustc reports the
// binding once; this compiler reports each call.
//
// Translated from rust-lang/rust tests/ui/borrowck/many-mutable-borrows.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  const std2::vector<int> v {};
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
  mut v.push_back(0); // expected-error {{cannot initialize a parameter of type 'std2::vector<int> ^' with an rvalue of type 'const std2::vector<int> ^'}}
}

// expected-note@*:* 15 {{passing argument to parameter 'self' here}}
