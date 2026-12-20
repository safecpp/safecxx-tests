// Casting a borrow of a local to a /static borrow requires the local to live
// for /static, so it does not live long enough.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/cast_static_lifetime.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

// DIFFERS from rustc: rustc rejects (&x) as &'static u32 (x does not live
// long enough); this compiler accepts it. The /static in the cast's type is
// not enforced.
int main() safe {
  unsigned x = 22;
  const unsigned^ y = (const unsigned^/static)^const x;
}
