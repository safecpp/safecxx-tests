// Elements read in constants from an array, a borrow of an array, and
// slices of it.
//
// Translated from rust-lang/rust tests/ui/consts/const-vecs-and-slices.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr [std::ptrdiff_t; 4] x{1, 2, 3, 4};
constexpr const [std::ptrdiff_t; dyn]^ y = ^const x;
constexpr const [std::ptrdiff_t; 4]^ z = ^const x;
constexpr const [std::ptrdiff_t; dyn]^ zz = ^const x;

static_assert(x[1] == 2);
static_assert(x[3] == 4);
static_assert(x[3] == y[3]);
static_assert((*z)[1] == 2);
static_assert((*z)[3] == 4);
static_assert((*z)[3] == y[3]);
static_assert(zz[1] == 2);
static_assert(zz[3] == 4);
static_assert(zz[3] == y[3]);
static_assert((*y)~length == 4 && (*zz)~length == 4);
