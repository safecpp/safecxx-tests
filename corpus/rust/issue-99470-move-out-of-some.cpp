// Moving the payload out of an optional reached through a shared borrow is
// rejected.
//
// The borrowed temporary becomes a local.
//
// Translated from rust-lang/rust tests/ui/moves/issue-99470-move-out-of-some.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::optional<std2::box<int>> o = .some(std2::box<int>(0));
  const std2::optional<std2::box<int>>^ x = ^const o;

  match(*x) { // expected-note {{the place involves a dereference of 'const std2::optional<std2::box<int>> ^'}}
    .some(rel _y) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .none => void();
  };
}
