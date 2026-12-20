// A value moved in a match guard can't be moved again by the guard of a
// later arm.
//
// Translated from rust-lang/rust tests/ui/moves/move-in-guard-1.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
bool take(T) safe { return false; }

int main() safe {
  std2::box<int> x(1);

  (int, int) v = (1, 2);

  match(v) {
    [1, _] if take(rel x) => void(); // expected-note {{'x' relocated here}}
    [_, 2] if take(rel x) => void(); // expected-error {{cannot use 'x' of type 'std2::box<int>' after it may have been relocated}}
    _ => void();
  };
}
