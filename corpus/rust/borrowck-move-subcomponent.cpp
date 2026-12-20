// Moving a field out of a struct while the struct is borrowed is rejected:
// the borrow checker considers every prefix of the moved path.
//
// Rust's destructuring "let S { x: ax } = a;" becomes a move of the field.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-move-subcomponent.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct S {
  std2::box<int> x;
};

template<class T>
void f(T _) safe { }

int main() safe {
  S a { std2::box<int>(1) };
  const S^ pb = ^const a;            // expected-note {{shared borrow of 'a' created here}}
  std2::box<int> ax = rel a.x;       // expected-error {{cannot relocate 'a.x' while it is borrowed}}
  f(pb);                             // expected-note {{borrow later used here, through 'pb'}}
}
