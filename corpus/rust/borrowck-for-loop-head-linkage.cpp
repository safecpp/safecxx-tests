// Mutating a vector inside a ranged-for loop over it is rejected: the loop
// holds a borrow of the vector for its whole body.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-for-loop-head-linkage.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<int> vector { 1, 2 };
  for (int x : vector) {       // expected-note 2 {{shared borrow of 'vector' created here}} \
                               // expected-note 2 {{borrow later used here, through '__iter1'}}
    size_t cap = vector.capacity();
    mut vector.push_back(0);   // expected-error-re {{{{.*borrow.*}}}}
    mut vector[1] = 5;         // expected-error-re {{{{.*borrow.*}}}}
  }
}
