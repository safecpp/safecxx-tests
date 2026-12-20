// Writing through a subscript of an uninitialized slice borrow is rejected.
//
// Rust's second declaration is "let mut"; C++ locals are always mutable, so
// both are the same declaration, each in its own block.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-use-in-index-lvalue.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-slice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void test() safe {
  {
    [int; dyn]^ w; // expected-note {{'w' declared here}}
    w[5] = 0;      // expected-error {{cannot use uninitialized object 'w' of type '[int; dyn] ^'}}
  }
  {
    [int; dyn]^ w; // expected-note {{'w' declared here}}
    w[5] = 0;      // expected-error {{cannot use uninitialized object 'w' of type '[int; dyn] ^'}}
  }
}

int main() safe { test(); }
