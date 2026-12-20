// Assigning a variable from an expression that reads it while it is still
// uninitialized is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-init-plus-equal.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void test() safe {
  int v; // expected-note {{'v' declared here}}
  v = v + 1; // expected-error {{cannot use uninitialized object 'v' of type 'int'}}
  int w = v;
}

int main() safe {
}
