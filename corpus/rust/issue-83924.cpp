// Iterating a mutable borrow of a vector twice.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-83924.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety
#include <std2.h>

// DIFFERS from rustc: rustc rejects the second loop over v, because the
// first "for n in v" moves the &mut Vec into IntoIterator::into_iter (no
// implicit reborrow through a generic parameter); this compiler accepts it,
// because a ranged for over a borrow reborrows it. Not a soundness issue.
int main() safe {
  std2::vector<int> values { 10, 11, 12 };
  std2::vector<int>^ v = ^values;

  int max = 0;

  for (int^ n : v) {
    max = max > *n ? max : *n;
  }

  std2::println(max);
  std2::println("Converting to percentages of maximum value...");
  for (int^ n : v) {
    *n = 100 * (*n) / max;
  }
  std2::println(values.size());
}
