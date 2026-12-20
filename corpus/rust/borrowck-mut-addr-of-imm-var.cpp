// A mutable borrow of an immutable (const) variable is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-mut-addr-of-imm-var.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrow, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  const int x = 3;
  int^ y = ^x; // expected-error {{cannot initialize a variable of type 'int ^' with an rvalue of type 'const int ^'}}
  *y = 5;
  std2::println(*y);
}
