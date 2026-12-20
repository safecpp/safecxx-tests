// Returning a borrow derived from a borrow of a temporary is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/borrowed-universal-error.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

const unsigned^ gimme(const (unsigned,)^ x) safe {
  return ^const x->0;
}

auto foo/(a)(const (unsigned,)^/a x) safe -> const unsigned^/a {
  unsigned v = 22;
  return gimme(^const (v,)); // expected-error {{a temporary goes out of scope while it is still borrowed}}
                             // expected-note@-1 {{shared borrow of a temporary created here}}
}

int main() safe {}
