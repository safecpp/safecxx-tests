// A function that calls itself without end is an error when a constant
// needs its value: the evaluation stops at the depth limit.
//
// Translated from rust-lang/rust tests/ui/consts/recursive.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fconstexpr-depth=64 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
template<class T>
constexpr void f(T x) safe { f(x); }

constexpr int g(int x) safe { return g(x + 0); }
constexpr int X = g(1); // expected-error {{must be initialized by a constant expression}}

constexpr int depth(int n) safe { return n == 0 ? 0 : 1 + depth(n - 1); }
static_assert(depth(32) == 32);
constexpr int too_deep = depth(100); // expected-error {{must be initialized by a constant expression}}
