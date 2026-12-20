// An assignment after a break in an infinite loop is unreachable, so the
// variable is uninitialized after the loop.
//
// Rust's "loop" becomes "for (;;)".
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-break-uninit.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int foo() safe {
  int x; // expected-note {{'x' declared here}}
  for (;;) {
    break;
    x = 0;
  }
  std2::println(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
  return 17;
}

int main() safe { std2::println(foo()); }
