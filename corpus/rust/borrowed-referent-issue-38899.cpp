// While a mutable borrow of a borrow parameter is live, borrowing what the
// parameter reaches is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/borrowed-referent-issue-38899.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Block/(a) {
  const unsigned char^/a current;
  const unsigned char^/a unrelated;
};

void bump/(a)(Block/a^ block) safe {
  Block/a^ ^ x = ^block; // expected-note {{mutable borrow of 'block' created here}}
  std2::println(*(*x)->current);
  const unsigned char^/a p = ^const *block->current; // expected-error {{cannot borrow '*block->current' while it is mutably borrowed}}
  drp x; // expected-note {{borrow later used here, through 'x'}}
  drp p;
}

int main() safe {}
