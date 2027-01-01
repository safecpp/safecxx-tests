// Constants made from an element of a constant array, an element of a
// constant slice, and a field of a constant struct, nested or not.
//
// Translated from rust-lang/rust tests/ui/consts/const-fields-and-indexing.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr [std::ptrdiff_t; 4] x{1, 2, 3, 4};
constexpr std::ptrdiff_t p = x[2];
constexpr const [std::ptrdiff_t; dyn]^ y = ^const x;
constexpr std::ptrdiff_t q = y[2];

struct S { int a; int b; };
constexpr S s{10, 20};
constexpr int t = s.b;

struct D { int d; int e; };
struct K { int a; int b; D c; };
constexpr K k{10, 20, D{30, 40}};
constexpr int m = k.c.e;

static_assert(p == 3);
static_assert(q == 3);
static_assert(t == 20);
static_assert(m == 40);
