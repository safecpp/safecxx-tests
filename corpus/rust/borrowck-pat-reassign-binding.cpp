// Assigning to an optional inside the match arm that borrows its payload is
// rejected while the borrow is still used.
//
// Rust's drop(i) becomes a call to a by-value drop function, and the
// trailing x.clone() becomes cpy x.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-pat-reassign-binding.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
void drop(T _) safe { }

int main() safe {
  std2::optional<int> x = .none;
  match (x) {
    // On this arm, no borrow has occurred.
    .none => void(x = .some(0));
    // On this arm, i is an outstanding borrow.
    .some(^const i) => void(x = .some(*i + 1)), drop(i);
    // expected-error@-1 {{cannot write to 'x' while it is borrowed}}
    // expected-note@-2 {{shared borrow of 'x.some' created here}}
    // expected-note@-3 {{borrow later used here, through 'i'}}
  };
  auto _ = cpy x; // just to prevent liveness warnings
}
