// A borrow of a field of a temporary can't be returned from the function.
//
// Rust's "let &Foo(ref x) = &id(Foo(3));" becomes a match on a borrow of
// the temporary that binds a shared borrow of its field.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-borrow-from-temporary.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template <class T>
T id(T x) safe { return x; }

struct Foo { int f0; };

// The temporaries of a match operand end with the statement, as in Rust.
auto foo/(a)() safe -> const int^/a {
  const int^ x = match(*^const id(Foo { 3 })) -> const int^ { // expected-error {{a temporary goes out of scope while it is still borrowed}} \
                                                              // expected-note {{shared borrow of a temporary created here}}
    [^const x] => x;
  };
  return x; // expected-note {{borrow later used here, through 'x'}}
}

int main() safe {
}
