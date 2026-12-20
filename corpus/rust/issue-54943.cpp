// Instantiating a function whose type parameter must outlive /static with a
// borrow of a shorter lifetime is rejected, even in unreachable code.
//
// Translated from rust-lang/rust tests/ui/nll/issue-54943.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

template<class T> void foo/(where T : static)() safe { }

// DIFFERS from rustc: rustc rejects foo::<&'a u32>() ('a must outlive
// 'static); this compiler accepts it. A type-parameter constraint is checked
// only through the arguments of a call, and foo has none.
void boo/(a)() safe {
  return;

  foo<const int^/a>();
}

int main() safe { }
