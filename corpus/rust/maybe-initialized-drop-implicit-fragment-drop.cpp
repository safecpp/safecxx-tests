// Dropping the field that holds the borrow early; rustc still treats the
// rest of the struct's drop at scope end as a use of the borrow (its FIXME
// says this should be accepted one day), and so does this compiler.
//
// Translated from rust-lang/rust tests/ui/nll/maybe-initialized-drop-implicit-fragment-drop.rs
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
  drp foo.b;
  x = 1;            // expected-error {{cannot write to 'x' while it is mutably borrowed}}
}                   // expected-note {{borrow later used here, through 'foo'}}
