// Match bindings can't move boxes out of a choice reached through a shared
// borrow.
//
// Rust's by-value bindings of non-Copy payloads move; here they are the
// binding mode "rel". Rust borrows a temporary; here it is a named local.
// rustc reports one error at the match, with a note per binding; this
// compiler reports an error per binding, with a note at the match.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-move-error-many-places.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using B = std2::box<unsigned>;

choice Foo {
  Foo1(B, B),
  Foo2(B),
  Foo3(B),
  Foo4(B),
  Foo5(B),
  Foo6(B),
  Foo7(B),
  Foo8(B),
};

void blah() safe {
  Foo tmp = Foo::Foo1(B(1u), B(2u));
  const Foo^ f = ^const tmp;
  match(*f) { // expected-note 9 {{the place involves a dereference of 'const Foo ^'}}
    .Foo1([rel num1, // expected-error {{rel operand does not refer to an owned place}}
           rel num2]) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .Foo2(rel num) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .Foo3(rel num) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .Foo4(rel num) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .Foo5(rel num) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .Foo6(rel num) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .Foo7(rel num) => void(); // expected-error {{rel operand does not refer to an owned place}}
    .Foo8(rel num) => void(); // expected-error {{rel operand does not refer to an owned place}}
  };
}

int main() safe {}
