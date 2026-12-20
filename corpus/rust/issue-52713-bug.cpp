// Writing to a variable while a shared borrow of it is still to be used is
// rejected, even when an earlier return path does not use the borrow.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-52713-bug.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

auto foo/(a)(unsigned^/a x_param) safe -> unsigned {
  unsigned x = 22;
  const unsigned^ y = ^const x; // expected-note {{shared borrow of 'x' created here}}
  if (false) {
    return x;
  }

  x += 1; // expected-error {{cannot write to 'x' while it is borrowed}}
  std2::println(*y); // expected-note {{borrow later used here, through 'y'}}
  return 0;
}

int main() safe { }
