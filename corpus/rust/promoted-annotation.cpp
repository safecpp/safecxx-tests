// Calling a pointer to drop<const int^/a> requires its argument to live for
// the function's /a, so a borrow of a local does not live long enough.
//
// Rust's std::mem::drop is a function template drop here.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/promoted-annotation.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T> void drop(T x) safe { } // expected-note {{candidate template ignored}}

// DIFFERS from rustc: rustc accepts taking the address of drop::<&'a i32>
// and rejects only the call f(&x) (x does not live long enough); this
// compiler rejects taking the address of a specialization whose argument
// names the function's lifetime /a, so the call is never checked.
void foo/(a)() safe {
  int x = 0;
  auto f = &drop<const int^/a>; // expected-error {{address of overloaded function 'drop' does not match required type}}
  f(^const x);
}

int main() safe { }
