// Reading a variable in an else-if branch that no earlier branch on its
// path assigned is rejected.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-if-elseif-else-uninitialezed.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  unsigned internal_code; // expected-note {{'internal_code' declared here}}
  bool is_admin = true;
  int access_level = 2;
  if (is_admin) {
    if (access_level == 1) {
      internal_code = 101;
    } else if (access_level == 2) {
      std2::println("Admin access pending for code: {}", internal_code); // expected-error {{cannot use uninitialized object 'internal_code' of type 'unsigned int'}}
    } else {
      internal_code = 103;
    }
  } else {
    internal_code = 404;
  }
}
