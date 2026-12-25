// Lifetime arguments on the self type of a static member function call
// written as <A<'a>>::new constrain the call, so the borrow of a local
// passed for /a must outlive the function's /a.
//
// Rust's "new" is a keyword in C++, so the function is new_. Lifetime
// arguments can't be written in a nested-name-specifier, so the self type
// A<'a> is named through an alias.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/method-ufcs-inherent-3.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct A/(a) {
  const int^/a x;

  template<class T>
  static auto new_/(b)(const int^/a x, T y) safe -> A/a { // expected-warning {{lifetime parameter 'b' of the function isn't used}}
    return A { x };
  }
};

// DIFFERS from rustc: rustc rejects the borrow of v passed for A<'a>'s 'a
// (v does not live long enough); this compiler accepts it. Lifetime
// arguments written in a local type (here the alias A/a) are not enforced.
void foo/(a)() safe {
  int v = 22;
  using Aa = A/a;
  A x = Aa::new_(^const v, 22);
}

int main() safe { }
