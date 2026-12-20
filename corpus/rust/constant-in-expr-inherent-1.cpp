// A constant of a class whose type names the class's lifetime /a has
// lifetime /a when named through Foo/a, so returning it as /static is
// rejected.
//
// Rust's associated constant is a static constexpr data member. Rust
// promotes &22 to a 'static borrow; here the 22 is a named constant.
// Lifetime arguments can't be written in a nested-name-specifier, so the
// type Foo<'a> is named through an alias.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/constant-in-expr-inherent-1.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

constexpr unsigned twenty_two = 22;

struct Foo/(a) {
  const unsigned^/a x;

  static constexpr const unsigned^ const/a C = ^const twenty_two;
};

// DIFFERS from rustc: rustc rejects returning <Foo<'a>>::C, of type
// &'a u32, as &'static u32; this compiler accepts it. The class lifetime /a
// in a static data member's type is not tied to the lifetime argument the
// member is named with.
auto foo/(a)(const unsigned^/a) safe -> const unsigned^/static {
  using Fa = Foo/a;
  return Fa::C;
}

int main() safe {
}
