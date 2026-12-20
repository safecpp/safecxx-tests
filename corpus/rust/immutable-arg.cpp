// Assigning to an immutable by-value parameter is rejected.
//
// Rust's immutable binding becomes a const parameter.
//
// Translated from rust-lang/rust tests/ui/borrowck/immutable-arg.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-safe
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void foo(const unsigned _x) safe { // expected-note {{variable '_x' declared const here}}
  _x = 4; // expected-error {{cannot assign to variable '_x' with const-qualified type 'const unsigned int'}}
}

int main() safe { }
