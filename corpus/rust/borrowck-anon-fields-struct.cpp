// Mutable borrows of different fields of a struct, taken through match
// bindings, don't conflict; two of the same field do.
//
// The tuple struct Y(usize, usize) becomes a struct matched with an aggregate
// pattern, and Rust's "ref mut a" binding becomes the binding mode "^a".
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-anon-fields-struct.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-mut
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Y { unsigned long f0; unsigned long f1; };

void distinct_variant() safe {
  Y y { 1, 2 };
  unsigned long^ a = match(mut y) -> unsigned long^ {
    [^a, _] => a;
  };
  unsigned long^ b = match(mut y) -> unsigned long^ {
    [_, ^b] => b;
  };
  *a += 1;
  *b += 1;
}

void same_variant() safe {
  Y y { 1, 2 };
  unsigned long^ a = match(mut y) -> unsigned long^ {
    [^a, _] => a; // expected-note {{mutable borrow of 'y.f0' created here}}
  };
  unsigned long^ b = match(mut y) -> unsigned long^ {
    [^b, _] => b; // expected-error {{cannot mutably borrow 'y.f0' while it is mutably borrowed}}
  };
  *a += 1; // expected-note {{borrow later used here, through 'a'}}
  *b += 1;
}

int main() safe {
}
