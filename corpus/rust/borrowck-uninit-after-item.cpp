// Passing a variable that was declared but never initialized is rejected.
//
// Rust declares baz inside main, between the declaration and the use; C++
// has no local functions, so baz is declared just before main.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-uninit-after-item.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void baz(int _x) safe { }

int main() safe {
  int bar; // expected-note {{'bar' declared here}}
  baz(bar); // expected-error {{cannot use uninitialized object 'bar' of type 'int'}}
}
