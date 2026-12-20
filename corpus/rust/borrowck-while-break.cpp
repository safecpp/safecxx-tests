// A variable assigned only inside a loop that may run zero times is
// possibly uninitialized after it.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-while-break.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void test(bool cond) safe {
  int v; // expected-note {{'v' declared here}}
  while (cond) {
    v = 3;
    break;
  }
  std2::println(v); // expected-error {{cannot use potentially uninitialized object 'v' of type 'int'}}
}

int main() safe {
  test(true);
}
