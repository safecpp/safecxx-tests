// Extending a vector from a shared borrow of itself is rejected; a shared
// borrow used only in the argument of a two-phase push is accepted.
//
// Vec::extend(&Vec) becomes append_range of the vector's slice.
//
// Translated from rust-lang/rust tests/ui/borrowck/two-phase-reservation-sharing-interference-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void double_conflicts() safe {
  std2::vector<int> v { 0, 1, 2 };
  const std2::vector<int>^ shared = ^const v; // expected-note {{shared borrow of 'v' created here}}

  mut v.append_range(shared->slice()); // expected-error {{cannot mutably borrow 'v' while it is borrowed}} \
                                       // expected-note {{borrow later used here}}
}

void activation_conflict() safe {
  std2::vector<int> v { 0, 1, 2 };

  mut v.append_range(v.slice()); // expected-error {{cannot mutably borrow 'v' while it is borrowed}} \
                                 // expected-note {{shared borrow of 'v' created here}} \
                                 // expected-note {{borrow later used here}}
}

void reservation_allowed() safe {
  std2::vector<size_t> v { 0, 1, 2 };
  const std2::vector<size_t>^ shared = ^const v;

  mut v.push_back(shared->size());
}

int main() safe { }
