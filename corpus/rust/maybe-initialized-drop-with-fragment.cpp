// Dropping a field that holds no borrow leaves the field that does, so the
// borrow is live until the struct is dropped at the end of the scope.
//
// Translated from rust-lang/rust tests/ui/nll/maybe-initialized-drop-with-fragment.rs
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
  drp foo.a;
  x = 1;            // expected-error {{cannot write to 'x' while it is mutably borrowed}}
}                   // expected-note {{borrow later used here, through 'foo'}}
