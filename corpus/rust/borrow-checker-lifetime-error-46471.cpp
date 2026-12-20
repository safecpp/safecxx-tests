// A borrow of a variable declared in an inner block can't be used after
// the block ends.
//
// Rust's block expression "let y = { let mut z = 0; &mut z };" becomes a
// borrow declared before the block and assigned inside it.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrow-checker-lifetime-error-46471.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  int^ y;
  {
    int z = 0;
    y = ^z; // expected-note {{mutable borrow of 'z' created here}}
  } // expected-error {{'z' goes out of scope while it is still borrowed}}
  std2::println(*y); // expected-note {{borrow later used here, through 'y'}}
}
