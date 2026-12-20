// Reading a variable in the else branch when only the then branch assigns
// it is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-if-else-uninitialized.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void foo(bool b) safe {
  int x; // expected-note {{'x' declared here}}
  if (b) {
    x = 1;
  } else {
    std2::println(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
  }
}

int main() safe {
  foo(true);
}
