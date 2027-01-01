// A constant that failed to evaluate makes the constants that use it fail
// too. Written for int, since C++ negates an i8 as an int.
//
// Translated from rust-lang/rust tests/ui/consts/const-err-multi.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

constexpr int I32_MIN = -2147483647 - 1;
constexpr int A = -I32_MIN; // expected-error {{must be initialized by a constant expression}}
constexpr int B = A; // expected-error {{must be initialized by a constant expression}}
constexpr unsigned char C = static_cast<unsigned char>(A); // expected-error {{must be initialized by a constant expression}}
constexpr int D = 50 - A; // expected-error {{must be initialized by a constant expression}}
