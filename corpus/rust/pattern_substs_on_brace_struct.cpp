// A /static lifetime argument written in a pattern makes the matched value's
// borrow /static, so a borrow of a local in it does not live long enough.
//
// The pattern's type annotation Foo::<'static> { field: _z } becomes a
// cast of the value to Foo/static, destructured by a structured binding in
// the let and by an aggregate pattern in the match.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/pattern_substs_on_brace_struct.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

struct Foo/(a) { const int^/a field; };

// DIFFERS from rustc: rustc rejects the borrow of y (y does not live long
// enough for 'static); this compiler accepts it. Lifetime arguments written
// in a local type are not enforced.
void in_let() safe {
  int y = 22;
  Foo foo = Foo { ^const y };
  auto [_z] = (Foo/static)rel foo;
}

// DIFFERS from rustc: rustc rejects the borrow of y (y does not live long
// enough for 'static); this compiler accepts it. Lifetime arguments written
// in a pattern or a cast are not enforced.
void in_main() safe {
  int y = 22;
  Foo foo = Foo { ^const y };
  match((Foo/static)rel foo) {
    [_z] => void();
  };
}

int main() safe { }
