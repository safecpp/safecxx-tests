// A value looked up in an immutable map can't be mutated: the lookup yields
// a shared borrow.
//
// Rust's HashMap is std2::unordered_map; its Index lookup things[k] is
// get(k).or_panic(). Rust's sort() becomes clear(), another mutating method:
// std2::sort on the shared slice is rejected only inside std2's
// implementation.
//
// Translated from rust-lang/rust tests/ui/borrowck/cannot-borrow-index-of-hashmap-in-for.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// The errors name std2::string, which the std2 module prints as
// std2::basic_string<char>: Clang leaves preferred_name out of modules.
// REQUIRES: safecxx-mut, safecxx-std2, std2-header
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  const std2::unordered_map<std2::string, std2::vector<std2::string>> things {};
  for (const std2::string^ src : things.keys()) {
    mut things.get(src).or_panic()->clear();
    // expected-error@-1 {{cannot initialize a parameter of type 'std2::vector<std2::string> ^' with an rvalue of type 'const std2::vector<std2::string> ^'}}
    // expected-note@*:* {{passing argument to parameter 'self' here}}
  }
}
