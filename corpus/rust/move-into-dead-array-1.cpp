// Assigning an element of an uninitialized array is rejected.
//
// Translated from rust-lang/rust tests/ui/moves/move-into-dead-array-1.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

struct D { unsigned char _x; };

D d() safe { return D { 0 }; }

void foo(unsigned long i) safe;

int main() safe {
  foo(1);
  foo(3);
}

// DIFFERS from rustc: rustc rejects assigning an element of the
// uninitialized array a; this compiler accepts it (it rejects the same
// assignment when the element type is int).
void foo(unsigned long i) safe {
  [D; 4] a;
  a[i] = d();
}
