// Moving a field out of the value shared by an rc or an arc is rejected.
//
// Translated from rust-lang/rust tests/ui/nll/issue-52086.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Bar { std2::vector<int> field; };

int main() safe {
  std2::rc<Bar> x(Bar { std2::vector<int>{} });
  drp x->field; // expected-error {{drp operand does not refer to an owned place}}
                // expected-note@-1 {{the place involves a dereference of 'const Bar *'}}

  std2::arc<Bar> y(Bar { std2::vector<int>{} });
  drp y->field; // expected-error {{drp operand does not refer to an owned place}}
                // expected-note@-1 {{the place involves a dereference of 'const Bar *'}}
}
