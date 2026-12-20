// Matching on a value while a mutable borrow of it, passed on to another
// variable, is still to be used is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/borrowed-match-issue-45045.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

choice Xyz {
  A,
  B,
};

int main() safe {
  Xyz e = Xyz::A();
  Xyz^ f = ^e; // expected-note 3 {{mutable borrow of 'e' created here}}
  Xyz^ g = f;
  match(e) { // expected-error {{cannot read 'e' while it is mutably borrowed}}
    .A => std2::println("a"); // expected-error {{cannot read 'e.choice.tag' while it is mutably borrowed}}
    .B => std2::println("b"); // expected-error {{cannot read 'e.choice.tag' while it is mutably borrowed}}
  };
  *g = Xyz::B(); // expected-note 3 {{borrow later used here, through 'g'}}
}
