// Arithmetic that overflows is an error in a constant.
// 
// Rust does the arithmetic of u8 and i8 at that width. C++ promotes both to
// int, where these sums fit, and unsigned arithmetic wraps by definition, so
// the cases are written for int, where the rule is the same in both
// languages. The index case is as in Rust.
//
// Translated from rust-lang/rust tests/ui/consts/const-err-early.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

constexpr int I32_MIN = -2147483647 - 1;
constexpr int A = -I32_MIN; // expected-error {{must be initialized by a constant expression}}
constexpr int B = 2000000000 + 2000000000; // expected-error {{must be initialized by a constant expression}}
constexpr int C = 2000000000 * 4; // expected-error {{must be initialized by a constant expression}}
constexpr int D = I32_MIN - (42 + 1); // expected-error {{must be initialized by a constant expression}}
constexpr [unsigned char; 1] one{5};
constexpr unsigned char EE = one[1]; // expected-error {{must be initialized by a constant expression}}

// DIFFERS from rustc: at the width of u8 these overflow in Rust; in C++ the
// operands are ints, and the results are converted.
constexpr unsigned char narrow = static_cast<unsigned char>(200 + 200);
static_assert(narrow == 144);
