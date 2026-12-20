// A local whose destructor reads the borrow it holds keeps that borrow live
// until the end of its scope: writing to the borrowed object, or letting it
// go out of scope first, is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/polonius/boring-local-drop-liveness.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct D/(a) {
  const std2::string^/a s;
  ~D() safe { std2::println(*self.s); }
};

void assigning_under_a_live_destructor/(a)(
    std2::string^/a x,
    std2::optional<const std2::string^/a>^ slot,
    const std2::string^/a y) safe {
  D d { y };
  *slot = .some(d.s);
  d = D { ^const *x };   // expected-note {{shared borrow of '*x' created here}}
  *x = std2::string();   // expected-error {{cannot write to '*x' while it is borrowed}}
}                        // expected-note {{borrow later used here, through 'd'}}

void dropping_under_a_live_destructor/(a)(const std2::string^/a x,
                                          std2::optional<const std2::string^/a>^ slot) safe {
  D d { x };
  *slot = .some(d.s);
  std2::string local = std2::string("gone");
  d = D { ^const local }; // expected-note {{shared borrow of 'local' created here}}
}                         // expected-error {{cannot drop 'local' while it is borrowed}} \
                          // expected-note {{borrow later used here, through 'd'}}

int main() safe { }
