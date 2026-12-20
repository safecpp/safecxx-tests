// A break or continue that skips the assignment leaves the variable
// uninitialized at the later read.
//
// Rust's "x = break" (the break runs before the assignment) is written as
// the jump followed by the assignment it skips.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-24267-flow-exit.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void foo1() safe;
void foo2() safe;

int main() safe {
  foo1();
  foo2();
}

void foo1() safe {
  int x; // expected-note {{'x' declared here}}
  for (;;) { break; x = 0; }
  std2::println(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}

void foo2() safe {
  int x; // expected-note {{'x' declared here}}
  for (int i = 0; i < 10; ++i) { continue; x = 0; }
  std2::println(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}
