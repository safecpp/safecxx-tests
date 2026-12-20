// Assigning to the match operand is fine in an arm with no borrow of it,
// and rejected in an arm whose binding borrows it while the borrow is used.
//
// Arms are expressions: the second arm's block becomes a comma expression
// that assigns x and then passes r to drop().
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-lend-flow-match.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

// Stands for Rust's drop(r): a use of the borrow.
void drop(const int^) safe {}

void separate_arms() safe {
  // Here both arms perform assignments, but only one is illegal.
  std2::optional<int> x = .none;
  match(x) {
    // It is ok to reassign x here, because there is in
    // fact no outstanding loan of x!
    .none => void(x = .some(0));
    .some(^const r) => void(x = .some(1)), drop(r); // expected-error {{cannot write to 'x' while it is borrowed}} \
                                                    // expected-note {{shared borrow of 'x.some' created here}} expected-note {{borrow later used here, through 'r'}}
  };
}

int main() safe {}
