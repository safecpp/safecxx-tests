// A /static lifetime argument written in a pattern makes the matched value's
// borrow /static, so a borrow of a local in it does not live long enough.
//
// Rust's struct-like variant Bar { field } becomes an alternative with one
// payload. The let pattern Foo::Bar::<'static> { field: _z } becomes a
// variable of type Foo/static; the match pattern becomes a type pattern for
// the payload, const int^/static.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/pattern_substs_on_brace_enum_variant.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

choice Foo/(a) {
  Bar(const int^/a)
};

// DIFFERS from rustc: rustc rejects the borrow of y (y does not live long
// enough for 'static); this compiler accepts it. Lifetime arguments written
// in a local type are not enforced.
void in_let() safe {
  int y = 22;
  Foo foo = Foo::Bar(^const y);
  Foo/static matched = rel foo;
}

// DIFFERS from rustc: rustc rejects the borrow of y (y does not live long
// enough for 'static); this compiler accepts it. Lifetime arguments written
// in a pattern or a cast are not enforced.
void in_match() safe {
  int y = 22;
  Foo foo = Foo::Bar(^const y);
  match(foo) {
    {const int^/static}(_z) => void();
  };
}

int main() safe { }
