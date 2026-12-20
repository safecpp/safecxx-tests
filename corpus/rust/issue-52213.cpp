// A borrow bound by a match pattern inside a borrowed tuple has the tuple
// borrow's lifetime; returning it with an unrelated lifetime is rejected.
//
// Rust matches (&t,) with ((u,),), binding u through both borrows by its
// default binding modes; patterns here don't look through borrows, so the
// match is on *t with a borrowing binding ^const u. Rust's block expression
// becomes a block that assigns x, declared without an initializer.
//
// Translated from rust-lang/rust tests/ui/nll/issue-52213.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
auto transmute_lifetime/(a, b)(const (T,)^/a t) safe -> const T^/b { // expected-note {{declare it with the outlives-constraint 'a : b' in the function's lifetime parameters}}
  return match(*t) -> const T^/b {
    [^const u] => u; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
  };
}

int main() safe {
  const int^ x;
  {
    std2::box<(int,)> y((42,));
    x = transmute_lifetime(^const *y); // expected-note {{in instantiation of function template specialization 'transmute_lifetime<int>' requested here}}
  }

  std2::println(*x);
}
