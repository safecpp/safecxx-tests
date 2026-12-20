// Pushing to a vector inside the argument of a call on one of its elements
// is rejected: the element's mutable borrow is already taken.
//
// Rust's block argument "{ v.push(format!("foo")); "World!" }" becomes a
// call to a function that pushes through a mutable borrow and returns the
// string.
//
// Translated from rust-lang/rust tests/ui/borrowck/two-phase-sneaky.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

std2::string_view push_then_world(std2::vector<std2::string>^ v) safe {
  mut v.push_back(std2::string("foo"));
  return "World!";
}

int main() safe {
  std2::vector<std2::string> v {};
  mut v.push_back(std2::string("Hello, "));
  mut v[0].append(push_then_world(^v)); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}} \
                                        // expected-note {{mutable borrow of 'v' created here}} \
                                        // expected-note {{borrow later used here}}
}
