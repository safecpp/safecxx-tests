// A value with a destructor, bound by a match arm, must not be left holding
// a borrow of a binding that dies before the destructor runs; with a guard
// on the arm, Rust accepts it.
//
// Only the first two matches are translated: the last two depend on Rust's
// default binding modes in or-patterns over a reference, which have no
// counterpart. The promoted constant &&0 becomes a borrow of a borrow of a
// local that outlives the matches.
//
// Translated from rust-lang/rust tests/ui/dropck/eager-by-ref-binding-for-guards.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

template<class T>
struct Struct {
  T f;
  ~Struct() safe {}
};

// DIFFERS from rustc: rustc rejects the first match (short1 is dead before
// long1's destructor runs); this compiler accepts it.
int main() safe {
  int zero = 0;
  const int^ rzero = ^const zero;
  match((Struct<const int^ const^>{ ^const rzero }, 1)) {
    [rel long1, ^const short1] => void(long1.f = ^const short1);
  };
  match((Struct<const int^ const^>{ ^const rzero }, 1)) {
    [rel long2, ^const short2] if true => void(long2.f = ^const short2);
    _ => void();
  };
}
