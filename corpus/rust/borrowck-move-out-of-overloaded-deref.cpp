// A string can't be moved out of an rc by dereferencing it.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-move-out-of-overloaded-deref.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// The errors name std2::string, which the std2 module prints as
// std2::basic_string<char>: Clang leaves preferred_name out of modules.
// REQUIRES: safecxx-borrowck, safecxx-std2, std2-header
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::string _x = *std2::rc<std2::string>(std2::string("hi")); // expected-error {{implicit copy from an lvalue of type 'std2::string'}}
}
