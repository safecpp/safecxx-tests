// A constant struct that holds a tuple and another struct, and a tuple
// pattern that takes one element of it.
//
// Translated from rust-lang/rust tests/ui/consts/const-rec-and-tup.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
struct Pair { double a; double b; };
struct AnotherPair { (long long, long long) x; Pair y; };

constexpr AnotherPair y{
  ((long long)0xf0f0f0f0f0f0f0f0ull, (long long)0xababababababababull),
  Pair{3.14159265358979323846, 2.7182818284590452354}};

constexpr long long first() safe {
  return match(y.x) -> long long { [p, _] => p; };
}
static_assert(first() == -1085102592571150096);
static_assert(y.x.1 == (long long)0xababababababababull);
static_assert(y.y.a > 3.14 && y.y.b < 2.72);
