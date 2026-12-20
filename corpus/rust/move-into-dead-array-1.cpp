// Assigning an element of an uninitialized array is rejected.
//
// Translated from rust-lang/rust tests/ui/moves/move-into-dead-array-1.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct D { unsigned char _x; };

D d() safe { return D { 0 }; }

void foo(unsigned long i) safe;

int main() safe {
  foo(1);
  foo(3);
}

void foo(unsigned long i) safe {
  [D; 4] a; // expected-note {{'a' declared here}}
  a[i] = d(); // expected-error {{cannot use uninitialized object 'a.__elems' of type 'D[4]'}}
}
