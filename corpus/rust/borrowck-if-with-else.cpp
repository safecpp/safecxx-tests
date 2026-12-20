// A variable assigned only in the else branch may be uninitialized after
// the if.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-if-with-else.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

// expected-no-diagnostics

void foo(int x) safe { std2::println(x); }

// DIFFERS from rustc: rustc rejects the use of x after the if; this compiler
// accepts it. Its initialization analysis drops the branch a constant
// condition never takes, so x is always assigned; rustc doesn't fold
// "1 > 2". The same code with a non-constant condition is rejected.
int main() safe {
  int x;
  if (1 > 2) {
    std2::println("whoops");
  } else {
    x = 10;
  }
  foo(x);
}
