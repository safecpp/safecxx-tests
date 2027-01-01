// An overflow in a constant, directly and in the argument of a constexpr
// function. Written for int: unsigned subtraction wraps in C++.
//
// Translated from rust-lang/rust tests/ui/consts/const-eval/issue-43197.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

constexpr int I32_MIN = -2147483647 - 1;
constexpr int foo(int x) safe { return x; }

int main() {
  constexpr int X = I32_MIN - 1; // expected-error {{must be initialized by a constant expression}}
  constexpr int Y = foo(I32_MIN - 1); // expected-error {{must be initialized by a constant expression}}
  return 0;
}
