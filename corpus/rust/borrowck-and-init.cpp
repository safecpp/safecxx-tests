// A variable assigned only in the right operand of a short-circuit && may
// be uninitialized after it.
//
// Rust's block expression "{ i = 5; true }" becomes "(i = 5) > 0": a
// parenthesized comma expression is a tuple in the dialect.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-and-init.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  int i; // expected-note {{'i' declared here}}
  std2::println(false && (i = 5) > 0);
  std2::println(i); // expected-error {{cannot use uninitialized object 'i' of type 'int'}}
}
