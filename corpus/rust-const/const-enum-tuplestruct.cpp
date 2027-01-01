// A constant tuple with a choice as its first element: a pattern takes the
// element after it.
//
// Translated from rust-lang/rust tests/ui/consts/const-enum-tuplestruct.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
choice E { V16(unsigned short), V32(unsigned) };
using S = (E, unsigned short, unsigned short);
constexpr S C = (E::V16(0xDEAD), (unsigned short)0x600D, (unsigned short)0xBAD);

constexpr unsigned short middle() safe {
  return match(C) -> unsigned short { [_, n, _] => n; };
}
static_assert(middle() != 0xBAD);
static_assert(middle() == 0x600D);
