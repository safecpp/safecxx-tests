// An index outside a constant slice is an error in a constant.
//
// Translated from rust-lang/rust tests/ui/consts/const-slice-oob.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
constexpr [unsigned; 3] elements{1, 2, 3};
constexpr const [unsigned; dyn]^ FOO = ^const elements;
constexpr unsigned BAR = FOO[5]; // expected-error {{must be initialized by a constant expression}}
constexpr unsigned LAST = FOO[2];
static_assert(LAST == 3);
