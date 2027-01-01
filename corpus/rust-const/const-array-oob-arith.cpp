// Constants worked out from the elements of a constant array, as an index
// and as an array bound. Rust's two mismatched array lengths are C++'s
// "excess elements" and a bound of the wrong size.
//
// Translated from rust-lang/rust tests/ui/consts/const-array-oob-arith.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <cstddef>

constexpr [int; 6] ARR{42, 43, 44, 45, 46, 47};
constexpr std::size_t IDX = 3;
constexpr int VAL = ARR[IDX];
static_assert(VAL == 45);
constexpr [int; static_cast<std::size_t>(ARR[0] - 41)] BONG{5};
static_assert(BONG~length == 1);
// DIFFERS from rustc: an initializer with fewer elements than the array is
// not an error in C++; the rest are zero.
constexpr [int; static_cast<std::size_t>(ARR[0] - 40)] BLUB{5};
static_assert(BLUB~length == 2 && BLUB[1] == 0);
constexpr [int; static_cast<std::size_t>(ARR[0] - 41)] BOO{5, 99}; // expected-error {{excess elements in struct initializer}}
