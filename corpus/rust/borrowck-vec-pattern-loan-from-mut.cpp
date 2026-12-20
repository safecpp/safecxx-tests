// Pushing to a vector while a subslice of it, bound by a slice pattern over
// a mutable slice of the vector, is still used is rejected.
//
// Rust's slice pattern becomes a length test and std2::subslice for the
// "ref tail @ .." binding (a shared view of the mutable slice).
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-vec-pattern-loan-from-mut.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void a() safe {
  std2::vector<int> v { 1, 2, 3 };
  [int; dyn]^ vb = mut v.slice(); // expected-note {{mutable borrow of 'v' created here}}
  if ((*vb)~length >= 1) {
    int _a = vb[0];
    const [int; dyn]^ tail = std2::subslice<const int>(vb, 1, (*vb)~length);
    mut v.push_back(tail[0] + tail[1]); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}} expected-note {{borrow later used here, through 'tail'}}
  }
}

int main() safe { }
