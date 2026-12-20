// Calling a static member function of a class whose lifetimes carry an
// outlives-constraint (b : a) requires the caller to prove it.
//
// Rust's unreachable!() is a std2::panic.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/wf-self-type.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Foo/(a, b where b : a) {
  const ()^ const/b ^/a p;

  static auto xmute(const ()^/b a) safe -> const ()^/a {
    std2::panic("internal error: entered unreachable code");
  }
};

auto foo/(a, b)(const ()^/b u) safe -> const ()^/a { // expected-note {{declare it with the outlives-constraint 'b : a'}}
  return Foo::xmute(u); // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}

int main() safe { }
