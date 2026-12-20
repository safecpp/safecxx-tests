// Pushing to a vector inside a loop over a shared or mutable borrow of it
// is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/mutate-vec-while-iterating.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<int> values { 1, 2, 3 };

  for (const int^ value : ^const values) { // expected-note {{shared borrow of 'values' created here}} \
                                           // expected-note {{borrow later used here, through '__iter1'}}
    if (*value == 2) {
      mut values.push_back(4); // expected-error {{cannot mutably borrow 'values' while it is borrowed}}
    }
  }
}

void mutate_while_iterating_mut() safe {
  std2::vector<int> values { 1, 2, 3 };

  for (int^ value : ^values) { // expected-note {{mutable borrow of 'values' created here}} \
                               // expected-note {{borrow later used here, through '__iter1'}}
    if (*value == 2) {
      mut values.push_back(4); // expected-error {{cannot mutably borrow 'values' while it is mutably borrowed}}
    }
  }
}
