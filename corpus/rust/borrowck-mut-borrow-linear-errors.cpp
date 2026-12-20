// Each of three pushes of a new mutable borrow of x into a vector that
// already holds one (from an earlier loop iteration) is rejected once: one
// error per conflicting line, not one per pair of loans.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-mut-borrow-linear-errors.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  int x = 1;
  std2::vector<int^> addr {};
  while (true) {
    match (1) {
      1 => void(mut addr.push_back(^x)); // expected-error {{cannot mutably borrow 'x' while it is mutably borrowed}} expected-note {{borrow later used here}}
      2 => void(mut addr.push_back(^x)); // expected-error {{cannot mutably borrow 'x' while it is mutably borrowed}} expected-note {{borrow later used here}}
      _ => void(mut addr.push_back(^x)); // expected-error {{cannot mutably borrow 'x' while it is mutably borrowed}} expected-note 3 {{mutable borrow of 'x' created here}} expected-note {{borrow later used here}}
    };
  }
}
