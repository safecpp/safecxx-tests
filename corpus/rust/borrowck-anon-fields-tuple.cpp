// Mutable borrows of different elements of a tuple, taken through match
// bindings, don't conflict; two of the same element do.
//
// Rust's "ref mut a" binding becomes the binding mode "^a".
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-anon-fields-tuple.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-mut
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void distinct_variant() safe {
  (int, int) y = (1, 2);
  int^ a = match(mut y) -> int^ {
    [^a, _] => a;
  };
  int^ b = match(mut y) -> int^ {
    [_, ^b] => b;
  };
  *a += 1;
  *b += 1;
}

void same_variant() safe {
  (int, int) y = (1, 2);
  int^ a = match(mut y) -> int^ {
    [^a, _] => a; // expected-note {{mutable borrow of 'y.0' created here}}
  };
  int^ b = match(mut y) -> int^ {
    [^b, _] => b; // expected-error {{cannot mutably borrow 'y.0' while it is mutably borrowed}}
  };
  *a += 1; // expected-note {{borrow later used here, through 'a'}}
  *b += 1;
}

int main() safe {
}
