// Moving a string into a struct, parenthesized or not, makes later borrows
// of it errors; copying it (also parenthesized) does not.
//
// Rust's implicit move of x becomes rel, and x.clone() becomes cpy, with the
// source's parentheses kept around the operand.
//
// Translated from rust-lang/rust tests/ui/moves/moves-based-on-type-distribute-copy-over-paren.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class A>
struct Foo { A f; };
template<class A>
void touch(const A^ _a) safe {}

void f00() safe {
  std2::string x("hi");
  Foo<std2::string> _y { rel x }; // expected-note {{'x' relocated here}}
  touch(x); // expected-error {{cannot use 'x' of type 'std2::string' (aka 'basic_string<char>') after it was relocated}}
}

void f05() safe {
  std2::string x("hi");
  Foo<std2::string> _y { rel (((x))) }; // expected-note {{'x' relocated here}}
  touch(x); // expected-error {{cannot use 'x' of type 'std2::string' (aka 'basic_string<char>') after it was relocated}}
}

void f10() safe {
  std2::string x("hi");
  Foo<std2::string> _y { cpy x };
  touch(x);
}

void f20() safe {
  std2::string x("hi");
  Foo<std2::string> _y { cpy (x) };
  touch(x);
}

void f30() safe {
  std2::string x("hi");
  Foo<std2::string> _y { cpy ((x)) };
  touch(x);
}

void f40() safe {
  std2::string x("hi");
  Foo<std2::string> _y { (((((cpy ((x))))))) };
  touch(x);
}

int main() safe {}
