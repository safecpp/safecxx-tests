// Reading an uninitialized variable in a loop condition is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-while-cond.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void f() {
  bool x;
  while (x) { } // expected-error {{cannot use uninitialized object 'x' of type 'bool'}}
                // expected-note@-2 {{'x' declared here}}
}
