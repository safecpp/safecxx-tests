// Borrows are followed through tuple fields and box contents: writing a
// tuple while a borrow of its field (through a reborrow) is live, and
// returning a borrow into a borrowed box as /static, are rejected.
//
// Rust's temporaries passed to foo and bar become locals.
//
// Translated from rust-lang/rust tests/ui/nll/guarantor-issue-46974.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int foo((int,)^ s) safe {
  (int,)^ t = ^*s; // this borrow should last for the entire function
                   // expected-note@-1 {{mutable borrow of '*s' created here}}
  const int^ x = ^const t->0;
  *s = (2,); // expected-error {{cannot write to '*s' while it is mutably borrowed}}
  return *x; // expected-note {{borrow later used here, through 'x'}}
}

auto bar(const std2::box<(int,)>^ s) safe -> const int^/static {
  return ^const (**s).0; // expected-error {{lifetime may not live long enough: the lifetime of 's' must outlive /static}}
}

int main() safe {
  (int,) a = (0,);
  foo(^a);
  std2::box<(int,)> b((1,));
  bar(b);
}
