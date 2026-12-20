// A guard on an or-pattern is tried once per alternative that matches, so
// a value it moves may be moved twice.
//
// Translated from rust-lang/rust tests/ui/moves/move-in-guard-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety
#include <std2.h>

template<class T>
bool take(T) safe { return false; }

// DIFFERS from rustc: rustc rejects the guard's move of x, since the guard
// may run again for the second alternative; this compiler accepts it.
int main() safe {
  std2::box<int> x(1);

  (int, int) v = (1, 2);

  match(v) {
    [1, _] |
    [_, 2] if take(rel x) => void();
    _ => void();
  };
}
