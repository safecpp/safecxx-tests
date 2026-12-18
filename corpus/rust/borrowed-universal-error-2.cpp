// Returning a borrow of a local is rejected, whatever lifetime the result names.
//
// Translated from rust-lang/rust tests/ui/nll/borrowed-universal-error-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto foo/(a)(const int^/a x) -> const int^/a {
  int v = 22;
  return ^const v; // expected-error {{'v' goes out of scope while it is still borrowed}}
                   // expected-note@-1 {{shared borrow of 'v' created here}}
                   // expected-warning@-2 {{address of stack memory associated with local variable 'v' returned}}
}
