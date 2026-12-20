// Storing a borrow of a temporary box's contents in a map that outlives
// the statement is rejected; a borrow of a named box is fine.
//
// Rust declares tmp uninitialized; std2::box has no default constructor,
// so tmp starts as a placeholder box that the later assignment replaces.
// Rust's HashMap becomes std2::unordered_map.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-borrowed-uniq-rvalue.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::box<unsigned long> tmp(0ul);
  std2::unordered_map<unsigned long, const unsigned long^> buggy_map {};
  mut buggy_map.insert(42, ^const *std2::box<unsigned long>(1)); // expected-error {{cannot drop a temporary while it is borrowed}} \
                                                                 // expected-note {{shared borrow of a temporary created here}}

  // but it is ok if we use a temporary
  tmp = std2::box<unsigned long>(2);
  mut buggy_map.insert(43, ^const *tmp); // expected-note {{borrow later used here, through 'buggy_map'}}
}
