// A borrow returned from a function, derived from a borrow of a temporary,
// can't be used after the temporary is destroyed.
//
// Rust's block expression as the argument becomes a block that assigns the
// call's result to x, declared without an initializer before it. The C++
// temporary is destroyed at the end of that assignment, before the block
// ends as in Rust.
//
// Translated from rust-lang/rust tests/ui/nll/borrowed-temporary-error.rs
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
    unsigned v = 22;
    x = gimme(^const (v,)); // expected-error {{a temporary goes out of scope while it is still borrowed}}
                            // expected-note@-1 {{shared borrow of a temporary created here}}
  }
  std2::println(*x);        // expected-note {{borrow later used here, through 'x'}}
}
