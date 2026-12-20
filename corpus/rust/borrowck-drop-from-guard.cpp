// A value moved in a match guard may be gone in a later arm, even when the
// guard fails.
//
// Rust's guard blocks "{ drop(my_str); false }" and the if-let guard
// "if let Some(()) = { drop(my_str); None }" become calls to helpers that
// take the string by value; the if-let guard becomes a match on the
// helper's optional result. The second my_str, which shadows the first in
// Rust, is my_str2.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-drop-from-guard.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void foo(std2::string) safe {}

bool drop_false(std2::string s) safe { return false; }
std2::optional<()> drop_none(std2::string s) safe { return .none; }

int main() safe {
  std2::string my_str("hello");
  match(std2::optional<int>(.some(42))) {
    .some(_) if drop_false(rel my_str) => void(); // expected-note {{'my_str' relocated here}}
    .some(_) => void();
    .none => foo(rel my_str); // expected-error {{cannot use 'my_str' of type 'std2::string' (aka 'basic_string<char>') after it may have been relocated}}
  };

  std2::string my_str2("hello");
  match(std2::optional<int>(.some(42))) {
    .some(_) if match(drop_none(rel my_str2)) { .some(_) => true; .none => false; } => void(); // expected-note {{'my_str2' relocated here}}
    .some(_) => void();
    .none => foo(rel my_str2); // expected-error {{cannot use 'my_str2' of type 'std2::string' (aka 'basic_string<char>') after it may have been relocated}}
  };
}
