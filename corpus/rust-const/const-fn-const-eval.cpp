// A constexpr function gives the bound of an array.
//
// Translated from rust-lang/rust tests/ui/consts/const-fn-const-eval.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr std::size_t add(std::size_t x, std::size_t y) safe { return x + y; }
constexpr [int; add(1, 2)] ARR{5, 6, 7};
static_assert(ARR~length == 3);
