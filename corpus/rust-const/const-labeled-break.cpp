// A loop whose condition leaves it. Rust's "'a: while break 'a {}" has no
// labelled break in C++; the loop that is left at once from its body is the
// nearest form.
//
// Translated from rust-lang/rust tests/ui/consts/const-labeled-break.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

constexpr int left_at_once() safe {
  int turns = 0;
  while (true) {
    break;
    ++turns;
  }
  return turns;
}
static_assert(left_at_once() == 0);
