// Writing an element of an array while a subslice of it, bound by a slice
// pattern, is still used is rejected.
//
// Rust's slice pattern [1, 2, ref tail @ ..] becomes a test of the first
// two elements (panicking like Rust's unreachable!() arm) and std2::subslice.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-vec-pattern-move-tail.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  [int; 4] a { 1, 2, 3, 4 };
  if (!(a[0] == 1 && a[1] == 2)) std2::panic("unreachable");
  const [int; dyn]^ t = std2::subslice<const int>(^const a, 2, 4); // expected-note {{shared borrow of 'a' created here}}
  std2::println(t[0]);
  a[2] = 0; // expected-error {{cannot write to 'a.__elems[2]' while it is borrowed}}
  std2::println(t[0]); // expected-note {{borrow later used here, through 't'}}
  int _ = t[0];
}
