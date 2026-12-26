// Moving a mutable borrow out of an optional in a loop is a use after move
// on the next iteration.
//
// Translated from rust-lang/rust tests/ui/borrowck/move-in-pattern-mut-in-loop.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  int x = 42;
  std2::optional<int^> opt = .some(^x);
  for (int i = 0; i < 5; ++i) {
    match(opt) { .some(rel _x) => void(); _ => void(); }; // expected-error {{cannot use 'opt' of type 'std2::optional<int ^>' after it may have been relocated}} \
                                                          // expected-note {{'opt.some' relocated here}}
  }
}
