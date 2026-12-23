// Calling a mutating method through a borrow of an optional while a
// mutable borrow of its payload, taken by a match binding, is still to be
// used is rejected.
//
// A match arm is an expression, so the arm's statements follow the match:
// the match yields the payload borrow (or leaves on none).
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-51117.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::optional<std2::string> foo = .some(std2::string("foo"));
  std2::optional<std2::string>^ bar = ^foo;
  std2::string^ baz = match(*bar) -> std2::string^ {
    .some(^baz) => baz; // expected-note {{mutable borrow of 'bar->some' created here}}
    .none => return 0;
  };
  mut bar->take(); // expected-error {{cannot mutably borrow '*bar' while it is mutably borrowed}}
  drp baz; // expected-note {{borrow later used here, through 'baz'}}
}
