// Moving out of a static item is rejected.
//
// Foo has a destructor so that, like the Rust struct, it is not Copy.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-17718-static-move.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Foo { ~Foo() safe { } };
const Foo INIT {};
const Foo FOO {}; // expected-note {{'FOO' is not a local variable}}

int main() safe {
  Foo _a = rel FOO; // expected-error {{rel operand does not refer to an owned place}}
}
