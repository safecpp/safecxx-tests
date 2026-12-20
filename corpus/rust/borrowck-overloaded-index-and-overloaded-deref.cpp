// A borrow taken through an overloaded subscript and then an overloaded
// dereference keeps the indexed object borrowed, so assigning to it is
// rejected.
//
// Rust's Index and Deref impls are operator[] and operator->; Rust's
// auto-deref in v[0].f is written v[0]->f.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-overloaded-index-and-overloaded-deref.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

using size_t = decltype(sizeof 0);

template<class T>
struct MyVec {
  T x;
  const T^ operator[](const self^, size_t _) safe { return ^const self->x; }
};

template<class T>
struct MyPtr {
  T x;
  const T^ operator->(const self^) safe { return ^const self->x; }
};

struct Foo { size_t f; };

void read(size_t _) safe { }

int main() safe {
  MyVec<MyPtr<Foo>> v { MyPtr<Foo> { Foo { 22 } } };
  const size_t^ i = ^const v[0]->f;                  // expected-note {{shared borrow of 'v' created here}}
  v = MyVec<MyPtr<Foo>> { MyPtr<Foo> { Foo { 23 } } }; // expected-error {{cannot write to 'v' while it is borrowed}}
  read(*i);                                          // expected-note {{borrow later used here, through 'i'}}
}
