// A call whose argument is the result of another call.
//
// Translated from rust-lang/rust tests/ui/consts/const-fn-nested.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

constexpr unsigned sub(unsigned x, unsigned y) safe { return x - y; }
constexpr unsigned X = sub(sub(88, 44), 22);
static_assert(X == 22);
