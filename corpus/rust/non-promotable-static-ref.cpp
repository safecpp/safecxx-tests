// A borrow of a temporary that is not a constant can't be passed as a
// static borrow.
//
// Translated from rust-lang/rust tests/ui/borrowck/non-promotable-static-ref.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void foo(const unsigned^/static) safe { }

template<class T>
T unpromotable(T t) safe { return t; }

int main() safe {
  foo(^const unpromotable(5u)); // expected-error {{a temporary goes out of scope while it is still borrowed}} \
                                // expected-note {{shared borrow of a temporary created here}}
}
