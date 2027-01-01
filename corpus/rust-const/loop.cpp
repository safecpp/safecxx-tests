// Loops in constants: a loop left with a value, while loops, loops left by a
// break, and a loop over a range. Rust refuses 'for' in a constant; Safe C++
// allows a loop over a std2 iterator there.
//
// Translated from rust-lang/rust tests/ui/consts/control-flow/loop.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr int left_with_value() safe {
  while (true) { return 4; }
}
static_assert(left_with_value() == 4);

constexpr int two_whiles() safe {
  int x = 0;
  while (x < 4) x += 1;
  while (x < 8) x += 1;
  return x;
}
static_assert(two_whiles() == 8);

// DIFFERS from rustc: 'for' over a range is not allowed in a Rust constant.
constexpr int two_fors() safe {
  int x = 0;
  for (int i : std2::views::iota(0, 4)) x += i;
  for (int i : std2::views::iota(0, 4)) x += i;
  return x;
}
static_assert(two_fors() == 12);

constexpr int two_loops() safe {
  int x = 0;
  while (true) {
    x += 1;
    if (x == 4) break;
  }
  while (true) {
    x += 1;
    if (x == 8) break;
  }
  return x;
}
static_assert(two_loops() == 8);

// while let None = Some(x) { }: the pattern never matches, so no turn.
constexpr int never_matches() safe {
  int x = 0;
  while (match(std2::optional<int>(.some(x)); .none)) { x += 1; }
  return x;
}
static_assert(never_matches() == 0);

// An array bound that is worked out with a loop.
constexpr std::size_t bound() safe {
  while (false) { }
  return 4;
}
constexpr [int; bound()] zeros{};
static_assert(zeros~length == 4);
