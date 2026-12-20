// A borrow of an inner-block local, assigned to a variable declared outside
// the block, can't be used after the block.
//
// Translated from rust-lang/rust tests/ui/nll/issue-52534-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

const unsigned^ foo(const unsigned^ x) safe {
  const unsigned^ y;

  {
    unsigned x = 32;
    y = ^const x; // expected-note {{shared borrow of 'x' created here}}
  } // expected-error {{'x' goes out of scope while it is still borrowed}}

  std2::println(*y); // expected-note {{borrow later used here, through 'y'}}
  return x;
}

int main() safe {}
