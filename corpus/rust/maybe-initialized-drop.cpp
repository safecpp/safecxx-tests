// A local whose destructor uses the borrow it holds keeps the borrow live
// until the end of its scope.
//
// Translated from rust-lang/rust tests/ui/nll/maybe-initialized-drop.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Wrap/(p) {
  int^/p p;
  ~Wrap() safe { *self.p += 1; }
};

int main() safe {
  int x = 0;
  Wrap wrap { ^x }; // expected-note {{mutable borrow of 'x' created here}}
  x = 1;            // expected-error {{cannot write to 'x' while it is mutably borrowed}}
}                   // expected-note {{borrow later used here, through 'wrap'}}
