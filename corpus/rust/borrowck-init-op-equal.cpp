// A compound assignment reads its uninitialized left operand.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-init-op-equal.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void test() safe {
  int v; // expected-note {{'v' declared here}}
  v += 1; // expected-error {{cannot use uninitialized object 'v' of type 'int'}}
  int w = v;
}

int main() safe {
}
