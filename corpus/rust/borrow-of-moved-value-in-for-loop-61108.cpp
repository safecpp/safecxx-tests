// A for loop over a vector by value consumes it, so using the vector after
// the loop is rejected.
//
// Rust's "for l in bad_letters" moves the vector into the loop; here the
// range is "rel bad_letters". Rust's char is a code point; char32_t.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrow-of-moved-value-in-for-loop-61108.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<char32_t> bad_letters { U'e', U't', U'o', U'i' };
  for (char32_t l : rel bad_letters) { // expected-note {{'bad_letters' relocated here}}
    // something here
  }
  mut bad_letters.push_back(U's'); // expected-error {{cannot use 'bad_letters' of type 'std2::vector<char32_t>' after it was relocated}}
}
