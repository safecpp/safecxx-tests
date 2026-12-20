// A mutable borrow moved out of a variable can't be used through that
// variable afterwards.
//
// Rust's block expression "{src};" moves the borrow out of src; here that
// is the expression statement "rel src;". Rust's Node is recursive
// (next: Option<Box<Node>>); std2::box<T> needs a complete T, so next holds
// an Option<Box<i32>> instead, which doesn't change what is checked. In b(),
// the borrowed temporary tuple is a named local t.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-issue-48962.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using Next = std2::optional<std2::box<int>>;

struct Node {
  int elem;
  Next next;
};

void a() safe {
  Node node {
    5,
    Next(.none),
  };
  Node^ src = ^node;
  rel src; // expected-note {{'src' relocated here}}
  src->next = Next(.none); // expected-error {{cannot use 'src' of type 'Node ^' after it was relocated}}
}

void b() safe {
  (int, int) t = (22, 44);
  (int, int)^ src = ^t;
  rel src; // expected-note {{'src' relocated here}}
  src->0 = 66; // expected-error {{cannot use 'src' of type '(int, int) ^' after it was relocated}}
}

int main() safe {
  a();
  b();
}
