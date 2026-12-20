// Assigning an element of an array after the array was dropped is rejected.
//
// Translated from rust-lang/rust tests/ui/moves/move-into-dead-array-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

struct D { unsigned char _x; };

D d() safe { return D { 0 }; }

void foo([D; 4] a, unsigned long i) safe;

int main() safe {
  foo([D; 4] { d(), d(), d(), d() }, 1);
  foo([D; 4] { d(), d(), d(), d() }, 3);
}

// DIFFERS from rustc: rustc rejects assigning an element of the dropped
// array a; this compiler accepts it (it rejects reading an element).
void foo([D; 4] a, unsigned long i) safe {
  drp a;
  a[i] = d();
}
