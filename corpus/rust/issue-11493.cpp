// A borrow of a temporary passed as the fallback of an unwrap-or outlives
// the temporary when the result is used later.
//
// Option::as_ref().unwrap_or(..) is written as one function returning a
// borrow of the payload or of the fallback.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-11493.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
T id(T x) safe { return x; }

auto as_ref_unwrap_or/(a)(const std2::optional<int>^/a x, const int^/a fallback) safe
    -> const int^/a {
  return match(*x) -> const int^/a {
    .some(^const v) => v;
    .none => fallback;
  };
}

int main() safe {
  std2::optional<int> x = .some(3);
  const int^ y = as_ref_unwrap_or(x, ^const id(5)); // expected-error {{a temporary goes out of scope while it is still borrowed}} \
                                                    // expected-note {{shared borrow of a temporary created here}}
  const int^ _ = y; // expected-note {{borrow later used here, through 'y'}}
}
