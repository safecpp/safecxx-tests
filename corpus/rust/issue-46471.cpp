// Returning a borrow of a local as a static borrow is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-46471.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto foo() safe -> const unsigned^/static {
  unsigned x = 0;
  return ^const x; // expected-error {{'x' goes out of scope while it is still borrowed}} \
                   // expected-note {{shared borrow of 'x' created here}} \
                   // expected-warning {{address of stack memory associated with local variable 'x' returned}}
}

int main() safe { }
