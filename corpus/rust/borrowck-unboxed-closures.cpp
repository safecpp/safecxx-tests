// Calling a closure while it is mutably borrowed is rejected, and so is
// calling a closure that changes its captures without the mutable context.
//
// Rust's Fn and FnMut bounds have no counterpart: a and b are templates, and
// since templates are borrow-checked per instantiation, inst() instantiates
// each with a closure of the matching kind. Rust's third function, c (an
// FnOnce closure called twice), is left out: a closure here can't consume
// its captures when called.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-unboxed-closures.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T>
void use_mut(T^ _) safe { }

template<class F>
void a(F f) safe {
  F^ g = ^f;  // expected-note {{mutable borrow of 'f' created here}}
  f(1, 2);    // expected-error {{cannot read 'f' while it is mutably borrowed}}
  use_mut(g); // expected-note {{borrow later used here, through 'g'}}
}

template<class F>
void b(F f) safe {
  f(1, 2);    // expected-error {{no matching function for call to object of type}}
}

void inst() safe {
  a([](int x, int y) safe { return x + y; }); // expected-note {{in instantiation of function template specialization}}
  int n = 0;
  b([n](int x, int y) mutable safe { n += x; return n + y; });
  // expected-note@-1 {{in instantiation of function template specialization}}
  // expected-note@-2 {{candidate function not viable: 'this' argument has type 'const}}
}

int main() safe { }
