// Assigning a second time to an immutable box variable or parameter is
// rejected.
//
// Rust's immutable bindings become const. C++ has no deferred
// initialization of a const variable, so test_drop_replace's
// "let b; b = Box::new(1);" is a const variable initialized in its
// declaration, the same form as test_call.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-45199.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void test_drop_replace() safe {
  const std2::box<long> b = std2::box<long>(1);
  b = std2::box<long>(2); // expected-error {{no viable overloaded '='}}
}

void test_call() safe {
  const std2::box<long> b = std2::box<long>(1);
  b = std2::box<long>(2); // expected-error {{no viable overloaded '='}}
}

void test_args(const std2::box<int> b) safe {
  b = std2::box<int>(2); // expected-error {{no viable overloaded '='}}
}

int main() safe { }

// expected-note@*:* 3 {{candidate function (the implicit copy assignment operator) not viable: 'this' argument has type 'const std2::box<}}
