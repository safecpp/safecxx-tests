// The complement of zero, halved, for each unsigned width: no overflow.
// C++ promotes the two narrow types to int, so the complement is cast back
// to the type first, which is what Rust's !0u8 is.
//
// Translated from rust-lang/rust tests/ui/consts/issue-23968-const-not-overflow.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

constexpr unsigned char U8_MAX_HALF = static_cast<unsigned char>(~0u) / 2;
constexpr unsigned short U16_MAX_HALF = static_cast<unsigned short>(~0u) / 2;
constexpr unsigned U32_MAX_HALF = ~0u / 2;
constexpr unsigned long long U64_MAX_HALF = ~0ull / 2;
static_assert(U8_MAX_HALF == 0x7f);
static_assert(U16_MAX_HALF == 0x7fff);
static_assert(U32_MAX_HALF == 0x7fffffff);
static_assert(U64_MAX_HALF == 0x7fffffffffffffffull);
