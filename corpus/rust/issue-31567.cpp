// Returning a borrow reached through a mutable borrow held by a by-value
// parameter whose destructor writes through that borrow is rejected.
//
// The tuple structs' field 0 becomes a member named _0; Rust's &s_inner.0,
// a &Box<u32> coerced to &u32, becomes ^const *s_inner->_0.
//
// Translated from rust-lang/rust tests/ui/nll/issue-31567.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct S { std2::box<unsigned> _0; };

struct VecWrapper/(a) {
  S^/a _0;
  ~VecWrapper() safe {
    *self._0 = S { std2::box<unsigned>(0u) };
  }
};

// v's destructor writes through v._0 while the returned borrow is live.
auto get_dangling/(a)(VecWrapper/a v) safe -> const unsigned^/a {
  const S^/a s_inner = ^const *v._0; // expected-note {{shared borrow of '*v._0' created here}}
  return ^const *s_inner->_0; // expected-error {{cannot drop 'v' while it is borrowed}} \
                              // expected-note {{borrow later used here, through 'v'}}
}

int main() safe {
  S s { std2::box<unsigned>(11u) };
  VecWrapper vw { ^s };
  const unsigned^ dangling = get_dangling(rel vw);
  std2::println(*dangling);
}
