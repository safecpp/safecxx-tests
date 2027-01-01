// Arithmetic on an 8-bit integer that leaves its range, in constants.
// DIFFERS from rustc in how it gets there: Rust's operators wrap in an
// optimized build; here the operands are promoted to int, so nothing
// overflows, and the conversion back to 8 bits keeps the low bits. The
// values are the same.
//
// Translated from rust-lang/rust tests/ui/consts/const-int-arithmetic-overflow.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
constexpr signed char add(signed char x, signed char y) safe { return (signed char)(x + y); }
constexpr signed char sub(signed char x, signed char y) safe { return (signed char)(x - y); }
constexpr signed char mul(signed char x, signed char y) safe { return (signed char)(x * y); }
constexpr signed char neg(signed char x) safe { return (signed char)(-x); }

static_assert(add(100, 100) == -56);
static_assert(sub(100, -100) == -56);
static_assert(mul(-100, -2) == -56);
static_assert(neg(-128) == -128);

// At the width of int nothing is promoted, and overflow is an error.
constexpr int add_int(int x, int y) safe { return x + y; }
constexpr int over = add_int(2147483647, 1); // expected-error {{must be initialized by a constant expression}}
