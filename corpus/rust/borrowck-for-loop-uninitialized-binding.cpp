// A variable assigned only in a loop body may be uninitialized after the
// loop, even when the loop runs zero times.
//
// Rust's "for _ in 0..0" becomes a counted for loop.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-for-loop-uninitialized-binding.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int f() safe {
  int x; // expected-note {{'x' declared here}}
  for (int i = 0; i < 0; ++i) { x = 10; }
  return x; // expected-error {{cannot use potentially uninitialized object 'x' of type 'int'}}
}

int main() safe { f(); }
