// Matching a choice reads its discriminant, which conflicts with a live
// mutable borrow of one of its payload's fields; a second mutable borrow
// of the same field conflicts too.
//
// Rust's "ref mut a" binding becomes the binding mode "^a"; the variant
// Y(usize, usize) holds a tuple, matched with an aggregate pattern.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-anon-fields-variant.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

choice Foo {
  X, Y(unsigned long, unsigned long)
};

void distinct_variant() safe {
  Foo y = Foo::Y(1, 2);
  unsigned long^ a = match(mut y) -> unsigned long^ {
    .Y([^a, _]) => a; // expected-note {{mutable borrow of 'y.Y.0' created here}}
    .X => std2::panic("X");
  };
  // While `a` and `b` are disjoint, borrowck doesn't know that `a` is not
  // also used for the discriminant of `Foo`, which it would be if `a` was a
  // reference.
  unsigned long^ b = match(mut y) -> unsigned long^ { // expected-error {{cannot read 'y' while it is mutably borrowed}}
    .Y([_, ^b]) => b;
    .X => std2::panic("X");
  };
  *a += 1; // expected-note {{borrow later used here, through 'a'}}
  *b += 1;
}

void same_variant() safe {
  Foo y = Foo::Y(1, 2);
  unsigned long^ a = match(mut y) -> unsigned long^ {
    .Y([^a, _]) => a; // expected-note 2 {{mutable borrow of 'y.Y.0' created here}}
    .X => std2::panic("X");
  };
  unsigned long^ b = match(mut y) -> unsigned long^ { // expected-error {{cannot read 'y' while it is mutably borrowed}}
    .Y([^b, _]) => b; // expected-error {{cannot mutably borrow 'y.Y.0' while it is mutably borrowed}}
    .X => std2::panic("X");
  };
  *a += 1; // expected-note 2 {{borrow later used here, through 'a'}}
  *b += 1;
}

int main() safe {
}
