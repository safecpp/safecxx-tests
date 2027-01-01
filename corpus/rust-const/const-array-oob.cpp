// An index outside a constant array is an error, in a constant and in an
// array bound.
//
// Translated from rust-lang/rust tests/ui/consts/const-array-oob.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <cstddef>

constexpr [std::size_t; 3] FOO{1, 2, 3};
constexpr std::size_t BAR = FOO[5]; // expected-error {{must be initialized by a constant expression}}
[unsigned; FOO[4]] BLUB{5, 6}; // expected-error {{non-type template argument is not a constant expression}}

static_assert(FOO[2] == 3);
