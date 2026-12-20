// Calling a function through a pointer keeps its outlives-constraints: the
// result outlives neither argument, so a borrow of a block's local, returned
// through it and used after the block, does not live long enough.
//
// Rust's block expression "let ptr = { ...; c };" becomes a variable
// assigned at the end of a block. Rust promotes &5 to a 'static borrow; here
// the 5 is a named constant.
//
// Translated from rust-lang/rust tests/ui/nll/promoted-bounds.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

auto shorten_lifetime/(a, b, min where a : min, b : min)(const int^/a a,
                                                         const int^/b b) safe
    -> const int^/min {
  if (*a < *b) {
    return a;
  } else {
    return b;
  }
}

const int five = 5;

int main() safe {
  auto promoted_fn_item_ref = &shorten_lifetime;

  const int^ a = ^const five;
  const int^ ptr;
  {
    int l = 3;
    const int^ b = ^const l; // expected-note {{shared borrow of 'l' created here}}
    const int^ c = promoted_fn_item_ref(a, b);
    ptr = c;
  }                          // expected-error {{'l' goes out of scope while it is still borrowed}}

  std2::println(*ptr);       // expected-note {{borrow later used here, through 'ptr'}}
}
