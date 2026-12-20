// A box can't be moved out through a shared borrow bound in a match arm.
//
// Match arms are expressions, so the arm's "let _b = *y;" becomes a call
// that initializes the by-value parameter _b from *y.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-issue-2657-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void take(std2::box<int> _b) safe {}

int main() safe {
  std2::optional<std2::box<int>> x = .some(std2::box<int>(1));
  match(x) {
    .some(^const y) => take(*y); // expected-error {{implicit copy from an lvalue of type 'std2::box<int>' is not allowed}}
    _ => void();
  };
}
