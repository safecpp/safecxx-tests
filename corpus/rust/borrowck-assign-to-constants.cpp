// Assigning to an immutable global is rejected.
//
// Rust's immutable static becomes a const global.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-assign-to-constants.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-safe
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

static const int foo = 5; // expected-note {{variable 'foo' declared const here}}

int main() safe {
  // assigning to various global constants
  foo = 6; // expected-error {{cannot assign to variable 'foo' with const-qualified type 'const int'}}
}
