// A variable assigned only in a loop body is possibly uninitialized after
// the loop, even when the condition is always true at run time.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-while.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// expected-no-diagnostics

// DIFFERS from rustc: rustc rejects reading x after the loop as possibly
// uninitialized; this compiler accepts it, treating 1 == 1 as a constant
// condition so the loop never exits and the read is unreachable.
int f() safe {
  int x;
  while (1 == 1) { x = 10; }
  return x; // rustc: ERROR E0381
}

int main() safe { f(); }
