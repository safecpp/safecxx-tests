// Returning a mutable borrow of a temporary is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/return-ref-to-temporary.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto bar/(a)() safe -> unsigned^/a {
  return ^4u; // expected-error {{a temporary goes out of scope while it is still borrowed}} \
              // expected-note {{mutable borrow of a temporary created here}} \
              // expected-warning {{returning address of local temporary object}}
}

int main() safe { }
