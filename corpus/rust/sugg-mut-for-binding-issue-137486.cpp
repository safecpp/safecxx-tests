// Assigning a mutable borrow of a temporary to a variable used after the
// statement is rejected: the temporary is destroyed at the end of the
// statement.
//
// Rust's Pin::new(&mut val) is a class Pin holding the mutable borrow. The
// shadowing redeclarations of s and ref_s become s2 and ref_s2, and
// print!("r1 = {}", ...) is std2::println of the value.
//
// Translated from rust-lang/rust tests/ui/nll/sugg-mut-for-binding-issue-137486.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Pin/(a) { unsigned char^/a pointer; };

int main() safe {
  std2::string s = std2::string("hello");
  std2::string^ ref_s = ^s;

  ref_s = ^std2::string("world"); // expected-error {{cannot drop a temporary while it is mutably borrowed}} \
                                  // expected-note {{mutable borrow of a temporary created here}}

  std2::println(*ref_s);          // expected-note {{borrow later used here, through 'ref_s'}}

  unsigned char val = 5;
  Pin s2 { ^val };
  Pin^ ref_s2 = ^s2;

  unsigned char val2 = 10;
  ref_s2 = ^Pin { ^val2 };        // expected-error {{a temporary goes out of scope while it is still borrowed}} \
                                  // expected-note {{mutable borrow of a temporary created here}}

  std2::println(*ref_s2->pointer); // expected-note {{borrow later used here, through 'ref_s2'}}
}
