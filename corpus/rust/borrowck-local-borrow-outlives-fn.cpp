// A borrow of a by-value parameter can't be returned with a static
// lifetime.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-local-borrow-outlives-fn.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto cplusplus_mode(int x) safe -> const int^/static {
  return ^const x; // expected-error {{'x' goes out of scope while it is still borrowed}}
                   // expected-note@-1 {{shared borrow of 'x' created here}}
                   // expected-warning@-2 {{address of stack memory associated with parameter 'x' returned}}
}

int main() safe {}
