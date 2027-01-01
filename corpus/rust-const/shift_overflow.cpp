// A shift by the width of the type or more is an error in the value of an
// enumerator, for a type wider than int as well.
//
// Translated from rust-lang/rust tests/ui/consts/const-eval/shift_overflow.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
enum class Foo : unsigned long long {
  X = 1ull << (0xffffffffull + 1), // expected-error {{is not a constant expression}}
  Y = 42,
};
constexpr unsigned long long shift(unsigned long long v, unsigned long long n) safe { return v << n; }
constexpr unsigned long long too_far = shift(1, 64); // expected-error {{must be initialized by a constant expression}}
static_assert(shift(1, 63) == 0x8000000000000000ull);
