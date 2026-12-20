// Returning a reborrow of a parameter with lifetime /a as /static is
// rejected.
//
// Translated from rust-lang/rust tests/ui/nll/closure-requirements/region-lbr-named-does-not-outlive-static.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto foo/(a)(const unsigned^/a x) safe -> const unsigned^/static { // expected-note {{declare it with the outlives-constraint 'a : static' in the function's lifetime parameters}}
  return ^const *x; // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}

int main() safe {}
