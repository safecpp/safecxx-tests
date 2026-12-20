// A borrow held in a field of a field of a local is still live at the end of
// the scope, when the local's destructor runs the field's destructor, so
// assigning to the borrowed variable before then is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/issue-54556-wrap-it-up.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Wrap/(p) {
  int^/p p;
  ~Wrap() safe { *self.p += 1; }
};

struct Foo/(p) { std2::string a; Wrap/p b; };

int main() safe {
  int x = 0;
  Wrap wrap { ^x }; // expected-note {{mutable borrow of 'x' created here}}
  std2::string s = std2::string("str");
  Foo foo { rel s, rel wrap };
  x = 1;            // expected-error {{cannot write to 'x' while it is mutably borrowed}}
}                   // expected-note {{borrow later used here, through 'foo'}}
