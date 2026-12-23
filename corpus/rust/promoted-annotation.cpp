// Taking the address of a specialization whose argument names a lifetime of
// the function, and calling it with a borrow of a local.
//
// Rust's std::mem::drop is a function template drop here.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/promoted-annotation.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

template<class T> void drop(T x) safe { }

// DIFFERS from rustc: rustc rejects the call f(&x), because the written
// lifetime 'a is part of drop::<&'a i32> and x does not live that long. Here
// a specialization has a lifetime parameter of its own in place of each
// lifetime its arguments bring, so f takes a borrow of any lifetime. Its body
// was checked for any lifetime too.
void foo/(a)() safe {
  int x = 0;
  auto f = &drop<const int^/a>;
  f(^const x);
}

int main() safe { }
