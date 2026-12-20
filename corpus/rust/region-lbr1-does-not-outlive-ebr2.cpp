// Returning a reborrow of a parameter with lifetime /a as one with an
// unrelated lifetime /b is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/closure-requirements/region-lbr1-does-not-outlive-ebr2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto foo/(a, b)(const unsigned^/a x, const unsigned^/b y) safe -> const unsigned^/b { // expected-note {{declare it with the outlives-constraint 'a : b' in the function's lifetime parameters}}
  return ^const *x; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
}

int main() safe {}
