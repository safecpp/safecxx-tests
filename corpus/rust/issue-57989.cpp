// Writing through a shared borrow is rejected.
//
// rustc also reports that *x is borrowed (by g) at the write. Here writing
// through a const borrow is a type error, and the borrow checker does not
// run on a function with type errors, so only the first error is reported.
//
// Translated from rust-lang/rust tests/ui/nll/issue-57989.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void f(const int^ x) safe {
  const int^ const^ g = ^const x;
  *x = 0; // expected-error {{read-only variable is not assignable}}
  const int^ h = *g;
}

int main() safe { }
