// Passing an uninitialized variable is rejected, and so is reading a value
// out of a tuple, array or struct declared without an initializer.
//
// Rust declares a, b, c and d with destructuring patterns and no
// initializer ("let (a, );"); C++ has no uninitialized structured bindings,
// so each is the aggregate itself and the read names its element.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-uninit.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void foo(int x) safe { std2::println(x); }

struct A { unsigned char _0; };
struct B { unsigned char d; };

int main() safe {
  int x;  // expected-note {{'x' declared here}}
  foo(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  (unsigned char,) a;     // expected-note {{'a' declared here}}
  [unsigned char; 1] b;   // expected-note {{'b' declared here}}
  A c;                    // expected-note {{'c' declared here}}
  B d;                    // expected-note {{'d' declared here}}
  (unsigned char, unsigned char, unsigned char, unsigned char) _ =
      (a.0, b[0], c._0, d.d);
  // expected-error@-1 {{cannot use uninitialized object 'a.0' of type 'unsigned char'}}
  // expected-error@-2 {{cannot use uninitialized object 'b.__elems[0]' of type 'unsigned char'}}
  // expected-error@-3 {{cannot use uninitialized object 'c._0' of type 'unsigned char'}}
  // expected-error@-4 {{cannot use uninitialized object 'd.d' of type 'unsigned char'}}
}
