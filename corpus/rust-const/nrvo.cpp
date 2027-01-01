// A function that builds its result in a local array, which another function
// writes through a mutable borrow, and returns it.
//
// Translated from rust-lang/rust tests/ui/consts/const-eval/nrvo.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

constexpr void init([unsigned char; 1024]^ buf) safe {
  buf[33] = 3;
  buf[444] = 4;
}

constexpr [unsigned char; 1024] nrvo() safe {
  [unsigned char; 1024] buf{};
  init(^buf);
  return buf;
}

constexpr [unsigned char; 1024] BUF = nrvo();
static_assert(BUF[33] == 3);
static_assert(BUF[19] == 0);
static_assert(BUF[444] == 4);
