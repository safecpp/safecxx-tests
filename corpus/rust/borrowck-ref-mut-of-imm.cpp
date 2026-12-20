// A mutable-borrow binding in a pattern over an immutable (const) value is
// rejected by rustc.
//
// Rust's "ref mut v" is the binding "^v" with the operand in the mutable
// context ("match (mut x)"); the parameter is const because Rust's x is not
// declared mut.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-ref-mut-of-imm.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

// expected-no-diagnostics

// DIFFERS from rustc: rustc rejects the "ref mut v" binding of an immutable
// value; this compiler accepts it and binds v as a shared borrow (writing
// through v is still rejected).
int destructure(const std2::optional<int> x) safe {
  return match (mut x) -> int {
    .none => 0;
    .some(^v) => *v; // rustc: ERROR cannot borrow as mutable
  };
}

int main() safe {
  int r = destructure(.some(22));
}
