// Local variables in a constexpr function: a copy of a parameter, a borrow
// of a changed parameter, and a variable of an inner block.
//
// Translated from rust-lang/rust tests/ui/consts/locals-in-const-fn.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr std::size_t foo(std::size_t i) safe {
  std::size_t x = i;
  return x;
}
constexpr std::size_t bar(std::size_t i) safe {
  i += 8;
  const std::size_t^ x = ^const i;
  return *x;
}
constexpr std::size_t boo(std::size_t i) safe {
  {
    std::size_t x = i;
    x += 10;
    i = x;
  }
  return i;
}
static_assert(foo(42) == 42);
static_assert(bar(42) == 50);
static_assert(boo(42) == 52);
