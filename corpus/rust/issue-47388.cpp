// Writing through a mutable borrow reached through a shared borrow is
// rejected.
//
// Rust's &(&mut fancy) borrows a temporary whose lifetime the let extends;
// here the mutable borrow is a local. Rust's auto-deref of fancy_ref.num is
// written (*fancy_ref)->num.
//
// Translated from rust-lang/rust tests/ui/nll/issue-47388.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct FancyNum {
  unsigned char num;
};

int main() safe {
  FancyNum fancy { 5 };
  FancyNum^ m = ^fancy;
  FancyNum^ const^ fancy_ref = ^const m;
  (*fancy_ref)->num = 6; // expected-error {{cannot write to '(*fancy_ref)->num': it is reached through a shared borrow}}
  std2::println((*fancy_ref)->num);
}
