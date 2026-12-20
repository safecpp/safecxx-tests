// Converting a function to a function pointer keeps the relation between its
// parameter's and its result's lifetimes, so calling the pointer with a /a
// borrow can't produce a /static one.
//
// Rust's foo body is panic!(); here it returns its argument, which has the
// same signature. Rust's "let f: fn(_) -> _ = foo;" becomes auto f = &foo.
//
// Translated from rust-lang/rust tests/ui/nll/mir_check_cast_reify.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// The where a : a clause makes 'a early bound in Rust.
auto foo/(a where a : a)(const unsigned^/a x) safe -> const unsigned^/a {
  return x;
}

auto bar/(a)(const unsigned^/a x) safe -> const unsigned^/static { // expected-note {{declare it with the outlives-constraint 'a : static'}}
  auto f = &foo;
  return f(x); // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}

int main() safe { }
