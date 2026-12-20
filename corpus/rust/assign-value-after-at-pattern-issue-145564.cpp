// Using a borrow, or a value, declared without an initializer is rejected.
//
// Rust's binding patterns (ref, ref mut, @) become borrow and value
// declarations without an initializer.
//
// Translated from rust-lang/rust tests/ui/moves/assign-value-after-at-pattern-issue-145564.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  int^ x;           // expected-note {{'x' declared here; initialize it in its declaration}}
  *x = 1;           // expected-error {{cannot use uninitialized object 'x' of type 'int ^'}}

  int a;            // expected-note {{'a' declared here; initialize it in its declaration}}
  std2::println(a); // expected-error {{cannot use uninitialized object 'a' of type 'int'}}

  const int^ c;      // expected-note {{'c' declared here; initialize it in its declaration}}
  std2::println(*c); // expected-error {{cannot use uninitialized object 'c' of type 'const int ^'}}

  const int^ e;      // expected-note {{'e' declared here; initialize it in its declaration}}
  std2::println(*e); // expected-error {{cannot use uninitialized object 'e' of type 'const int ^'}}

  int^ y;           // expected-note {{'y' declared here; initialize it in its declaration}}
  *y = 1;           // expected-error {{cannot use uninitialized object 'y' of type 'int ^'}}
}
