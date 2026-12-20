// Closures whose result borrows from their parameter.
//
// Rust's &3 is promoted to a 'static borrow; here the 3 is a named constant.
//
// Translated from rust-lang/rust tests/ui/nll/issue-58053.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

const int three = 3;

// DIFFERS from rustc: rustc rejects both closures (lifetime may not live
// long enough), because a closure's signature gets no lifetime elision: the
// result's lifetime is not the parameter's. This compiler accepts them,
// eliding the result's lifetime to the parameter's as for a function. The
// closures are sound as written, so this is not a soundness hole.
int main() safe {
  const int^ i = ^const three;

  auto f = [](const int^ x) safe -> const int^ { return x; };
  const int^ j = f(i);

  auto g = [](const int^ x) safe { return x; };
  const int^ k = g(i);
}
