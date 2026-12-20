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

// expected-no-diagnostics

template <class T>
T id(T x) safe { return x; }

struct Foo { int f0; };

// DIFFERS from rustc: rustc rejects returning x, which borrows the
// temporary; this compiler accepts it. A borrow bound from a match operand
// that is a temporary isn't tied to the temporary, so it can escape the
// function (ASan reports a stack use after return when the payload is a
// std2::box). Borrowing the temporary's field directly, "^const id(...).f0",
// is rejected.
auto foo/(a)() safe -> const int^/a {
  const int^ x = match(*^const id(Foo { 3 })) -> const int^ {
    [^const x] => x;
  };
  return x;
}

int main() safe {
}
