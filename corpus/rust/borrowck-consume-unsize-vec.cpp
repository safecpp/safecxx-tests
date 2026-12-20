// Moving a boxed array into a function twice is rejected.
//
// Rust's consume() takes Box<[i32]> and the call unsizes the Box<[i32; 5]>.
// std2::box can't hold a slice, so consume() takes the array box itself;
// the second move is what the test checks.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-consume-unsize-vec.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void consume(std2::box<[int; 5]>) safe {
}

void foo(std2::box<[int; 5]> b) safe {
  consume(rel b); // expected-note {{'b' relocated here}}
  consume(rel b); // expected-error {{cannot use 'b' of type 'std2::box<[int; 5]>' after it was relocated}}
}

int main() safe {
}
