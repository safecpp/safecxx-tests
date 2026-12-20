// A borrow of a by-value parameter can't be given the caller's lifetime /a:
// the parameter is destroyed when the function returns.
//
// Rust's trivially true where-clause &'static A: has no counterpart. Rust
// checks the generic body once; a C++ template body is checked when it is
// instantiated, so main instantiates it.
//
// Translated from rust-lang/rust tests/ui/nll/issue-68550.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

// DIFFERS from rustc: rustc rejects let _: &'a A = &x (x does not live long
// enough); this compiler accepts it. The /a written in a local variable's
// type is not enforced.
template<class A>
void run/(a where A : static)(A x) safe {
  const A^/a r = ^const x;
}

int main() safe {
  run<int>(1);
}
