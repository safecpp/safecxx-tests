// A pointer to a function returning either of two same-lifetime borrows
// can't be converted to a pointer to a function returning its first
// argument's borrow for any two lifetimes.
//
// Rust's for<'a> fn(...) pointer types are written as pointers to function
// types with their own lifetime parameters, auto/(a)(...) -> ...; make_it is
// declared without a body (Rust's is panic!()). Rust's std::mem::drop is a
// function template drop here.
//
// Translated from rust-lang/rust tests/ui/nll/relate_tys/hr-fn-aaa-as-aba.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

using AAA = auto/(a)(const unsigned^/a, const unsigned^/a) safe -> const unsigned^/a;
using ABA = auto/(a, b)(const unsigned^/a, const unsigned^/b) safe -> const unsigned^/a;

AAA* make_it() safe;

template<class T> void drop(T x) safe { }

void foo() safe {
  ABA* a = make_it(); // expected-error {{cannot initialize a variable of type 'ABA *'}}
  drop(a);
}

void bar() safe {
  // The code path for patterns is mildly different, so go ahead and
  // test that too:
  ABA* _ = make_it(); // expected-error {{cannot initialize a variable of type 'ABA *'}}
}

int main() safe { }
