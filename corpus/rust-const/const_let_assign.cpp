// Assigning to a member of a local in a constant expression.
//
// Translated from rust-lang/rust tests/ui/consts/const_let_assign.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

struct S { int value; };
constexpr int A() safe {
  S s{0};
  s.value = 1;
  return s.value;
}
static_assert(A() == 1);
