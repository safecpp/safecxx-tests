// A borrow stored in a slot that outlives the function stays live after the
// local that held it goes out of scope, and after the slot is cleared, so
// writing to the borrowed object is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/polonius/boring-local-liveness.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct D/(a) {
  const unsigned^/a p;
  ~D() safe {}
};

// The loan of *x flows into slot's region, which outlives /a and so is boring to NLLs.
void assigning_into_a_slot/(a)(unsigned^/a x, std2::optional<D/a>^ slot) safe {
  const unsigned^/a r = ^const *x; // expected-note {{shared borrow of '*x' created here}}
  *slot = .some(D { r });
  *x = 1; // expected-error {{cannot write to '*x' while it is borrowed}}
}

// The same, with the borrow confined to an inner scope and the slot cleared afterwards.
void clearing_the_slot_does_not_release_it/(a)(unsigned^/a x,
                                               std2::optional<D/a>^ slot) safe {
  {
    const unsigned^/a r = ^const *x; // expected-note {{shared borrow of '*x' created here}}
    *slot = .some(D { r });
  }
  *slot = .none;
  *x = 1; // expected-error {{cannot write to '*x' while it is borrowed}}
}

int main() safe { }
