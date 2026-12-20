// Dropping a string while a vector of views into it is still used is
// rejected.
//
// Rust's collect() of a.lines() becomes a loop pushing each line, and the
// loop over &b indexes b: iterating a vector of string_view with iter()
// does not compile (std2's slice_iterator over an element type that carries
// a lifetime).
//
// Translated from rust-lang/rust tests/ui/dropck/drop-with-active-borrows-1.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::string a("");
  std2::vector<std2::string_view> b{};
  for (std2::string_view l : a.str().lines()) // expected-note {{shared borrow of 'a' created here}}
    mut b.push_back(l);
  drp a; // expected-error {{cannot drop 'a' while it is borrowed}}
  for (size_t i = 0; i < b.size(); ++i) // expected-note {{borrow later used here, through 'b'}}
    std2::println(b[i]);
}
