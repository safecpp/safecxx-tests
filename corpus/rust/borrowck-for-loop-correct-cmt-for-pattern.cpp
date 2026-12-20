// A for loop over borrowed elements can't take the elements by value when
// they are not copyable: a mutable borrow, a box.
//
// Rust's pattern "for &a in it" dereferences each yielded borrow; here the
// loop variable p is the yielded borrow and the body initializes a from *p.
// Option::iter() has no std2 counterpart, so the two options become
// one-element vectors; the array field is iterated with a slice_iterator.
// The first loop's error comes from the borrow checker, which runs only
// when the file has no other errors, so the second RUN line checks it
// with the two box loops (rejected before borrow checking) left out.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-for-loop-correct-cmt-for-pattern.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DBORROWCK_ONLY -Xclang -verify=bc %s

#feature on safety
#include <std2.h>

struct Foo {
  [std2::box<int>; 3] a;
};

// DIFFERS from rustc: rustc accepts iterating a vector of mutable borrows
// through a shared borrow (only the move out of the element is an error);
// this compiler rejects the iteration too, with an error inside std2's
// make_iter impl for vector<int^> (its iter() result has no lifetime tied
// to self). x.iter() fails the same way, inside slice_iterator's make_iter.
int main() safe {
  int y = 1;
  std2::vector<int^> x {};
  mut x.push_back(^y);
  for (int^ const^ p : ^const x) { int^ a = *p; } // bc-error {{cannot mutably borrow '**p': it is reached through a shared borrow}} \
                                                  // bc-note {{in instantiation of member function}}
  // bc-error@*:* {{lifetime may not live long enough: the lifetime of 'self' must outlive the lifetime of the return value}}

#ifndef BORROWCK_ONLY
  Foo f {
    { std2::box<int>(3), std2::box<int>(4), std2::box<int>(5) },
  };
  for (const std2::box<int>^ p : std2::slice_iterator<const std2::box<int>>(^const f.a)) { std2::box<int> a = *p; } // expected-error {{implicit copy from an lvalue of type 'std2::box<int>' is not allowed}}

  std2::vector<std2::box<int>> x2 {};
  mut x2.push_back(std2::box<int>(1));
  for (const std2::box<int>^ p : ^const x2) { std2::box<int> a = *p; } // expected-error {{implicit copy from an lvalue of type 'std2::box<int>' is not allowed}}
#endif
}
