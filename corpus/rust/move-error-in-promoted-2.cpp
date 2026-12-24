// Moving an element out of an array by indexing is rejected.
//
// S has a destructor so that, like the Rust struct, it is not Copy.
//
// Translated from rust-lang/rust tests/ui/borrowck/move-error-in-promoted-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S { ~S() safe { } }; // expected-note {{'S' has a destructor and an implicit copy constructor}}

void foo() safe {
  const (S,)^ _ = ^const ([S; 1] { S { } }[0],); // expected-error {{copying 'S' is unsafe in a safe context}}
}

int main() safe { }
