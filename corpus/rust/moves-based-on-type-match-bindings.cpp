// A match binding that moves a field out of the operand leaves the operand
// partially moved, so borrowing it afterwards is rejected.
//
// Rust's struct pattern Foo {f} becomes an aggregate pattern with a moving
// binding.
//
// Translated from rust-lang/rust tests/ui/moves/moves-based-on-type-match-bindings.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class A>
struct Foo { A f; };
template<class A>
void touch(const A^ _a) safe {}

void f10() safe {
  Foo<std2::string> x { std2::string("hi") };

  match(x) {
    [rel f] => void(); // expected-note {{'x.f' relocated here}}
  };

  touch(x); // expected-error {{cannot use 'x' of type 'Foo<std2::string>' (aka 'Foo<basic_string<char>>') after it was relocated}}
}

int main() safe {}
