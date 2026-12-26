// Moving the payload out of an optional inside a loop moves it again on the
// next iteration.
//
// Rust's if let becomes a match with a wildcard arm.
//
// Translated from rust-lang/rust tests/ui/nll/issue-53807.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<bool> v{};
  mut v.push_back(true);
  mut v.push_back(true);
  std2::optional<std2::vector<bool>> maybe = .some(rel v);
  for (;;) {
    match(maybe) { // expected-error {{cannot use 'maybe' of type 'std2::optional<std2::vector<bool>>' after it may have been relocated}}
      .some(rel thing) => void(); // expected-note {{'maybe.some' relocated here}}
      _ => void();
    };
  }
}
