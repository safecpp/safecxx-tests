// A constant array of a choice, with an element matched in a constant.
//
// Translated from rust-lang/rust tests/ui/consts/const-enum-vector.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
choice E { V1(long), V0 };
constexpr [E; 3] C{E::V0(), E::V1(0xDEADBEE), E::V0()};

constexpr long payload(const E^ e) safe {
  return match(*e) -> long { .V1(n) => n; .V0 => -1; };
}
static_assert(payload(C[1]) == 0xDEADBEE);
static_assert(payload(C[2]) == -1);
static_assert(payload(C[0]) == -1);
