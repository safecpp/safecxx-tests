// A borrow returned from a function, derived from a borrow of a local in an
// inner block, can't be used after the block ends.
//
// Rust's block expression as the argument becomes a block that assigns the
// call's result to x, declared without an initializer before it.
//
// Translated from rust-lang/rust tests/ui/nll/borrowed-local-error.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

const unsigned^ gimme(const (unsigned,)^ x) safe {
  return ^const x->0;
}

int main() safe {
  const unsigned^ x;
  {
    (unsigned,) v = (22u,);
    x = gimme(^const v); // expected-note {{shared borrow of 'v' created here}}
  }                      // expected-error {{'v' goes out of scope while it is still borrowed}}
  std2::println(*x);     // expected-note {{borrow later used here, through 'x'}}
}
