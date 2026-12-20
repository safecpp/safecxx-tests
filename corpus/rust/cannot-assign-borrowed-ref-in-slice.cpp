// Storing a reborrow of *refr into a slice keeps *refr borrowed for as long
// as the slice's elements are used, so writing through refr is rejected.
//
// Rust's "let ref init = 0i32;" binds a borrow of a temporary; here the value
// is a named local. Rust's loop "for val in &mut *to" is an index loop (a
// ranged for over a slice of borrows fails inside std2's iterator).
//
// Translated from rust-lang/rust tests/ui/borrowck/cannot-assign-borrowed-ref-in-slice.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

auto save_ref/(a)(const int^/a refr, [const int^/a; dyn]^ to) safe -> void {
  for (size_t i = 0; i < (*to)~length; ++i) {
    to[i] = refr;
  }
}

int main() safe {
  int init_v = 0;
  const int^ init = ^const init_v;
  int refr_v = 1;
  int^ refr = ^refr_v;
  [const int^; 1] out { init };
  save_ref(^const *refr, ^out); // expected-note {{shared borrow of '*refr' created here}}
  // This shouldn't be allowed as refr is borrowed
  *refr = 3;                    // expected-error {{cannot write to '*refr' while it is borrowed}}
  // Prints 3?!
  std2::println(*out[0]);       // expected-note {{borrow later used here, through 'out'}}
}
