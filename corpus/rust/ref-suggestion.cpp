// Using a value after it was moved, or after a match moved part of it into a
// binding, is rejected.
//
// Rust's "x;" statements move x; they are written as drp x here. The
// shadowing redeclarations of x become x2 and x3.
//
// Translated from rust-lang/rust tests/ui/nll/ref-suggestion.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<int> x {1};
  std2::vector<int> y = rel x; // expected-note {{'x' relocated here}}
  drp x;                       // expected-error {{cannot use 'x' of type 'std2::vector<int>' after it was relocated}}

  std2::vector<int> x2 {1};
  std2::vector<int> y2 = rel x2; // expected-note {{'x2' relocated here}}
  drp x2;                        // expected-error {{cannot use 'x2' of type 'std2::vector<int>' after it was relocated}}

  (std2::optional<std2::vector<int>>, ()) x3 =
    (std2::optional<std2::vector<int>>::some(std2::vector<int>{1}), (,));

  match(x3) {
    [.some(rel y3), _] => void(); // expected-note {{'x3.0.some' relocated here}}
    _ => void();
  };
  drp x3; // expected-error {{cannot use 'x3' of type '(std2::optional<std2::vector<int>>, ())' after it may have been relocated}}
}
