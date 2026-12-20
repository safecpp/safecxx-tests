// A type that must outlive every lifetime must outlive /static, so a type
// parameter with no such bound, or a class holding a /a borrow, can't be
// used for it.
//
// Rust's "for<'u> T: 'u" is equivalent to T: 'static and is written as
// where T : static. Rust checks the generic body of test1 once; a C++
// template body is checked when it is instantiated, so instantiate
// instantiates it with a borrow type.
//
// Translated from rust-lang/rust tests/ui/nll/type-test-universe.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

template<class T>
void outlives_forall/(where T : static)() safe {
}

// DIFFERS from rustc: rustc rejects outlives_forall::<S>() (S does not live
// long enough); this compiler accepts it, also when S is a borrow with a
// lifetime shorter than /static. A type-parameter constraint is checked
// only through the arguments of a call, and outlives_forall has none.
template<class S>
void test1() safe {
  outlives_forall<S>();
}

void instantiate/(b)() safe {
  test1<const int^/b>();
}

struct Value/(a) { const ()^/a p; };

// DIFFERS from rustc: rustc rejects outlives_forall::<Value<'a>>() ('a must
// outlive 'static); this compiler accepts it, for the same reason.
void test2/(a)() safe {
  outlives_forall<Value/a>();
}

int main() safe { }
