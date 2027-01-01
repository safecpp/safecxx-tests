// A constexpr function that ends with a return statement gives an array
// bound (issue 43754), and one whose parameter is a tuple taken apart
// (const-fn-destructuring-arg.rs).
//
// Translated from rust-lang/rust tests/ui/consts/return-in-const-fn.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr std::size_t foo(std::size_t x) safe { return x; }
[int; foo(2)] two{};
static_assert(two~length == 2);

constexpr unsigned i((unsigned, unsigned) both) safe {
  return both.0 + both.1;
}
static_assert(i((3u, 4u)) == 7);
