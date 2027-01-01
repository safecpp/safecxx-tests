// A constant struct with a choice as its first member: the members after
// it are read at the right place.
//
// Translated from rust-lang/rust tests/ui/consts/const-enum-struct.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
choice E { V16(unsigned short), V32(unsigned) };
struct S { E a; unsigned short b; unsigned short c; };
constexpr S C{E::V16(0xDEAD), 0x600D, 0xBAD};

static_assert(C.b != 0xBAD);
static_assert(C.b == 0x600D);
static_assert(C.c == 0xBAD);
static_assert(match(C.a) -> bool { .V16(n) => n == 0xDEAD; .V32(_) => false; });
