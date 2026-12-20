// Returning a subslice of a local vector, bound by a slice pattern, is
// rejected: the vector is dropped at the end of the function.
//
// Rust's slice patterns become a length test (panicking where Rust's
// fallback arm panics) and std2::subslice for the "ref x @ .." binding.
// Rust shadows the vector with the slice "vec"; here the slice is vec_s.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-vec-pattern-element-loan.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

auto a/(a)() safe -> const [int; dyn]^/a {
  std2::vector<int> vec { 1, 2, 3, 4 };
  const [int; dyn]^ vec_s = vec.slice(); // expected-note {{shared borrow of 'vec' created here}}
  if ((*vec_s)~length < 1) std2::panic("a");
  const [int; dyn]^ tail = std2::subslice(vec_s, 1, (*vec_s)~length);
  return tail; // expected-error {{cannot drop 'vec' while it is borrowed}}
}

auto b/(a)() safe -> const [int; dyn]^/a {
  std2::vector<int> vec { 1, 2, 3, 4 };
  const [int; dyn]^ vec_s = vec.slice(); // expected-note {{shared borrow of 'vec' created here}}
  if ((*vec_s)~length < 1) std2::panic("b");
  const [int; dyn]^ init = std2::subslice(vec_s, 0, (*vec_s)~length - 1);
  return init; // expected-error {{cannot drop 'vec' while it is borrowed}}
}

auto c/(a)() safe -> const [int; dyn]^/a {
  std2::vector<int> vec { 1, 2, 3, 4 };
  const [int; dyn]^ vec_s = vec.slice(); // expected-note {{shared borrow of 'vec' created here}}
  if ((*vec_s)~length < 2) std2::panic("c");
  const [int; dyn]^ slice = std2::subslice(vec_s, 1, (*vec_s)~length - 1);
  return slice; // expected-error {{cannot drop 'vec' while it is borrowed}}
}

int main() safe { }
