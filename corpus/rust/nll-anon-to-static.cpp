// Reborrowing a parameter with an elided lifetime can't produce a /static
// borrow.
//
// Translated from rust-lang/rust tests/ui/nll/nll-anon-to-static.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto foo(const int^ x) safe -> const int^/static {
  return ^const *x; // expected-error {{lifetime may not live long enough: the lifetime of 'x' must outlive /static}}
}

int main() safe { }
