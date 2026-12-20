// Passing a moved string to a generic function a second time is rejected,
// when the first call goes through a copy of the function.
//
// Rust's run.clone() becomes a pointer to the specialization of run, and
// the unit value () becomes unit{}.
//
// Translated from rust-lang/rust tests/ui/moves/use-correct-generic-args-in-borrow-suggest.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using unit = ();

template<class F, class T>
void run(T value, F f) safe;

int main() safe {
  std2::string value{};
  auto r = run<unit, std2::string>;
  r(rel value, unit{});   // expected-note {{'value' relocated here}}
  run(rel value, unit{}); // expected-error {{cannot use 'value' of type 'std2::string' (aka 'basic_string<char>') after it was relocated}}
}

template<class F, class T>
void run(T value, F f) safe {}
