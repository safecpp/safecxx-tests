// A loop that never ends is an error in an array bound: the evaluation
// stops at the step limit. The loop is the Collatz sequence with the wrong
// end condition, so it goes round 4, 2, 1 for ever.
//
// Translated from rust-lang/rust tests/ui/consts/const-eval/infinite_loop.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fconstexpr-steps=100000 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
constexpr long long collatz(long long n, long long stop) safe {
  while (n != stop)
    n = n % 2 == 0 ? n / 2 : 3 * n + 1;
  return n;
}
static_assert(collatz(113383, 1) == 1);
[int; collatz(113383, 0)] s{}; // expected-error {{non-type template argument is not a constant expression}}
