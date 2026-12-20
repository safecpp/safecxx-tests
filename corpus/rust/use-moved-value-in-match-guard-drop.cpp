// A value dropped in a match guard may have been moved when a later arm
// uses it.
//
// Rust's guard blocks "{ drop(s); false }" and
// "if let Some(()) = { drop(s); None }" become calls that consume their
// argument and return false or none.
//
// Translated from rust-lang/rust tests/ui/borrowck/use-moved-value-in-match-guard-drop.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

bool drop_then_false(std2::string s) safe { return false; }
std2::optional<()> drop_then_none(std2::string s) safe { return .none; }

int main() safe {
  {
    std2::string s {};
    std2::string _s = match(0) -> std2::string {
      0 if drop_then_false(rel s) => std2::string("oops"); // expected-note {{'s' relocated here}}
      _ =>
        // This should trigger an error,
        // s could have been moved from.
        rel s; // expected-error {{cannot use 's' of type 'std2::string'}}
    };
  }

  {
    std2::string s {};
    std2::string _s = match(0) -> std2::string {
      0 if drop_then_none(rel s).is_some() => std2::string("oops"); // expected-note {{'s' relocated here}}
      _ => rel s; // expected-error {{cannot use 's' of type 'std2::string'}}
    };
  }
}
