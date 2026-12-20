// A variable assigned only in an if without else may be uninitialized
// after it.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-if-no-else.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void foo(int x) safe { std2::println(x); }

int main() safe {
  int x; if (1 > 2) { x = 10; } // expected-note {{'x' declared here}}
  foo(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}
