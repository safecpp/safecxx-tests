// A closure whose parameter must live for the enclosing function's /a can't
// be used as a function pointer taking a borrow of any lifetime.
//
// rustc reports two lifetime errors; here the conversion is a type error,
// reported once.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/issue-54124.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void test/(a)() safe {
  void (*f)(const ()^) safe = [](const ()^/a) safe {}; // expected-error {{no viable conversion from}} \
                                                       // expected-note {{candidate function}}
}

int main() safe {
  test();
}
