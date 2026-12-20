// Copying a borrow of a by-value parameter and returning the copy is
// rejected: the copy borrows the parameter, which dies at the return.
//
// Rust's (&x).clone() is cpy (^const x). Templates are borrow-checked per
// instantiation, so the test instantiates leak<int> (rustc checks the
// generic definition).
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-return-variable-on-stack-via-clone.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T>
auto leak/(a)(T x) safe -> const T^/a {
  return cpy (^const x);
  // expected-error@-1 {{'x' goes out of scope while it is still borrowed}}
  // expected-note@-2 {{shared borrow of 'x' created here}}
  // expected-warning@-3 {{address of stack memory associated with parameter 'x' returned}}
}

void instantiate() safe {
  const int^ p = leak(5); // expected-note {{in instantiation of function template specialization 'leak<int>' requested here}}
}

int main() safe { }
