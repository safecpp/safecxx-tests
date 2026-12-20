// A borrow flattened out of a borrow of a borrow keeps the original variable
// borrowed, so assigning to it while the result is used is rejected.
//
// Rust's &str becomes std2::string_view; returning x from flatten, which
// Rust auto-derefs, is written *x. The inner borrow's lifetime /b is left
// elided: a cv-qualifier after a lifetime argument (T const^/b const^/a)
// doesn't parse.
//
// Translated from rust-lang/rust tests/ui/nll/issue-48803.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
auto flatten/(a)(T const^ const^/a x) safe -> const T^/a {
  return *x;
}

int main() safe {
  std2::string_view x = std2::string_view("original");
  const std2::string_view^ y = ^const x; // expected-note {{shared borrow of 'x' created here}}
  const std2::string_view^ const^ z = ^const y;
  const std2::string_view^ w = flatten(z);
  x = std2::string_view("modified"); // expected-error {{cannot write to 'x' while it is borrowed}}
  std2::println(*w); // prints "modified"
                     // expected-note@-1 {{borrow later used here, through 'w'}}
}
