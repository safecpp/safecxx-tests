// A constexpr function that takes a tuple or an array apart. Rust does it
// in the parameter; here a match in the body does. Also covers
// const_let_irrefutable.rs.
//
// Translated from rust-lang/rust tests/ui/consts/const-fn-destructuring-arg.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
constexpr unsigned i((unsigned, unsigned) t) safe {
  return match(t) -> unsigned { [a, b] => a + b; };
}
constexpr int tup((int, int) t) safe {
  return t.0 + t.1;
}
constexpr int array([int; 2] a) safe {
  return a[0] + a[1];
}
static_assert(i((3u, 4u)) == 7);
static_assert(tup((3, 4)) == 7);
static_assert(array([int; 2]{3, 4}) == 7);
