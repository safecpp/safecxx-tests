// Constants that are borrows: of a slice of bytes from text, of a slice from
// an array, and of one number. Rust matches a value against such constants;
// the match is written as comparisons of the elements.
//
// Translated from rust-lang/rust tests/ui/consts/references.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr [unsigned char; 3] foo_bytes{'f', 'o', 'o'};
constexpr [unsigned char; 3] bar_bytes{1, 2, 3};
constexpr int forty_two = 42;
constexpr const [unsigned char; dyn]^ FOO = ^const foo_bytes;
constexpr const [unsigned char; dyn]^ BAR = ^const bar_bytes;
constexpr const int^ BOO = ^const forty_two;

constexpr bool same(const [unsigned char; dyn]^ a, const [unsigned char; dyn]^ b) safe {
  if ((*a)~length != (*b)~length) return false;
  for (std::size_t i = 0; i < (*a)~length; ++i)
    if (a[i] != b[i]) return false;
  return true;
}
// Which constant a slice is: 'a' for FOO, 'b' for BAR, 'c' for neither.
constexpr char which(const [unsigned char; dyn]^ s) safe {
  if (same(s, FOO)) return 'a';
  if (same(s, BAR)) return 'b';
  return 'c';
}
constexpr [unsigned char; 3] one_two_three{1, 2, 3};
static_assert(which(^const one_two_three) == 'b');
static_assert(which(^const foo_bytes) == 'a');
constexpr [unsigned char; 2] other{9, 9};
static_assert(which(^const other) == 'c');
static_assert(*BOO == 42);
constexpr int forty_three = 43;
static_assert(forty_three != *BOO);
