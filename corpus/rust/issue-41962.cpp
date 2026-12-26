// Moving the payload out of an optional inside a loop is a use after move
// on the next iteration.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-41962.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::optional<std2::vector<bool>> maybe = .some(std2::vector<bool> { true, true });

  for (;;) {
    match(maybe) {     // expected-error {{cannot use 'maybe' of type 'std2::optional<std2::vector<bool>>' after it may have been relocated}}
      .some(rel thing) => void(); // expected-note {{'maybe.some' relocated here}}
      _ => void();
    };
  }
}
