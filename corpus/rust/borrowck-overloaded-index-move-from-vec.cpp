// Moving a value out through an overloaded subscript (which returns a
// borrow) is rejected; borrowing through it is fine.
//
// Rust's implicit move "let bad = v[0];" is written rel v[0].
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-overloaded-index-move-from-vec.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
struct MyVec {
  std2::vector<T> data;
  const T^ operator[](const self^, size_t i) safe { return ^const self->data[i]; }
};

int main() safe {
  std2::vector<std2::box<int>> data {};
  mut data.push_back(std2::box<int>(1));
  mut data.push_back(std2::box<int>(2));
  mut data.push_back(std2::box<int>(3));
  MyVec<std2::box<int>> v { rel data };
  const std2::box<int>^ good = v[0]; // Shouldn't fail here
  std2::box<int> bad = rel v[0];
  // expected-error@-1 {{rel operand does not refer to an owned place}}
  // expected-note@-2 {{the place involves a dereference of 'const std2::box<int> ^'}}
}
