// Indexing an array expression with an index that is itself an expression,
// in a constant (issue 33903); an array indexed by one of its own elements
// (issue 29914); and writing an element of an array of arrays in a constexpr
// function (issue 79152).
//
// Translated from rust-lang/rust tests/ui/consts/issue-33903.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr [int; 2] pair{12, 34};
constexpr int FOO = pair[0 + 1];
static_assert(FOO == 34);

constexpr [std::size_t; 5] ARR{5, 4, 3, 2, 1};
static_assert(ARR[ARR[3]] == 3);

constexpr int foo() safe {
  [[int; 1]; 1] array{};
  array[0][0] = 1;
  return array[0][0];
}
static_assert(foo() == 1);
