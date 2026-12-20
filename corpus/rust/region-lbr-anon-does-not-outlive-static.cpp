// Returning a reborrow of a parameter with an elided lifetime as /static is
// rejected.
//
// Translated from rust-lang/rust tests/ui/nll/closure-requirements/region-lbr-anon-does-not-outlive-static.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto foo(const unsigned^ x) safe -> const unsigned^/static {
  return ^const *x; // expected-error {{lifetime may not live long enough: the lifetime of 'x' must outlive /static}}
}

int main() safe {}
