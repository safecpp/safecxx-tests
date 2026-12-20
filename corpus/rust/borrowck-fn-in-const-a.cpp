// A function whose address initializes a constant is still borrow
// checked: moving a string out through a shared borrow is rejected.
//
// Rust defines broken() inside the constant's initializer block; C++ has no
// nested functions, so it is defined just before the constant.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-fn-in-const-a.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

std2::string broken(const std2::string^ x) safe {
  return rel *x; // expected-error {{rel operand does not refer to an owned place}} \
                 // expected-note {{the place involves a dereference of 'const std2::string ^'}}
}

constexpr std2::string (*MOVE)(const std2::string^) safe = broken;

int main() safe {
  std2::string s{};
  std2::println(MOVE(s));
}
