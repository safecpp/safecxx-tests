// Reading a variable in the match arm that doesn't assign it is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-match-uninitialized.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  int x; // expected-note {{'x' declared here}}
  match(true) {
    true => void(x = 42);
    false => std2::println(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
  };
}
