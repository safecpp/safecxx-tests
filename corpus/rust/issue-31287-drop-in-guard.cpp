// Dropping the scrutinee in a match guard makes it unusable in the later
// arms.
//
// Rust's guard blocks "{ drop(a); false }" and
// "if let Some(()) = { drop(a); None }" become calls that consume their
// argument and return false or none.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-31287-drop-in-guard.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using opt_string = std2::optional<std2::string>;

bool drop_then_false(opt_string a) safe { return false; }
std2::optional<()> drop_then_none(opt_string a) safe { return .none; }

int main() safe {
  {
    opt_string a = .some(std2::string("..."));
    opt_string b = match(a) -> opt_string {
      .some(_) if drop_then_false(rel a) => .none; // expected-note {{'a' relocated here}}
      x @ _ => rel x; // expected-error {{cannot use 'a' of type 'opt_string'}}
    };
  }

  {
    opt_string a = .some(std2::string("..."));
    opt_string b = match(a) -> opt_string {
      .some(_) if drop_then_none(rel a).is_some() => .none; // expected-note {{'a' relocated here}}
      x @ _ => rel x; // expected-error {{cannot use 'a' of type 'opt_string'}}
    };
  }
}
