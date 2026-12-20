// A variable declared without an initializer inside a loop is uninitialized
// on every iteration, so reading it is rejected; initialized locals in a loop
// are fine.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-storage-dead.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void ok() safe {
  while (true) {
    int _x = 1;
  }
}

void also_ok() safe {
  while (true) {
    std2::string _x {};
  }
}

void fail() safe {
  while (true) {
    int x;          // expected-note {{'x' declared here}}
    int _ = x + 1;  // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
  }
}

int main() safe {
  ok();
  also_ok();
  fail();
}
