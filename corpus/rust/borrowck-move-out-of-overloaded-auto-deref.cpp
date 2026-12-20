// A method that consumes its object can't be called on a value reached by
// dereferencing an rc: that would move the value out of the rc.
//
// Rust's autoderef picks Vec::into_iter(self) through the Rc; here the
// by-value overload of iter() is selected explicitly with "rel".
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-move-out-of-overloaded-auto-deref.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  auto _x = (rel *std2::rc<std2::vector<int>>(std2::vector<int>{ 1, 2 })).iter(); // expected-error {{rel operand does not refer to an owned place}} \
                 // expected-note {{the place involves a dereference of 'const std2::vector<int> ^'}}
}
