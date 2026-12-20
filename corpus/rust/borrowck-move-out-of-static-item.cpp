// Moving out of a global (static) object is rejected.
//
// Foo has a destructor so that, like the Rust struct, it is not copyable.
// Rust's struct update syntax "Foo { foo: 4, ..f }" takes no field from f,
// so it becomes a plain initialization.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-move-out-of-static-item.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Foo {
  int foo;
  ~Foo() safe { }
};

const Foo BAR { 5 }; // expected-note {{'BAR' is not a local variable}}

void test(Foo f) safe {
  Foo g { 4 };
  std2::println(g.foo);
}

int main() safe {
  test(rel BAR); // expected-error {{rel operand does not refer to an owned place}}
}
