// Moving a payload out of a field reached through an overloaded dereference
// is rejected.
//
// Rust's Deref and DerefMut impls are const and mutable operator->; Rust's
// "if let Some(mut val) = ..." is a match with a moving binding and a
// fallback arm, and (&mut wrap).field is (*^wrap)->field. NonCopy has a
// destructor so that, like the Rust struct, it is not copyable.
//
// Translated from rust-lang/rust tests/ui/borrowck/deref-field-pattern-ref-suggestion-issue-146995.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-choice, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
struct Wrap {
  T _0;
  const T^ operator->(const self^) safe { return ^const self->_0; }
  T^ operator->(self^) safe { return ^self->_0; }
};

struct NonCopy {
  () _0;
  ~NonCopy() safe { }
};

struct Struct {
  std2::optional<NonCopy> field;
};

void take(Wrap<Struct> wrap) safe {
  match (mut wrap->field) { // expected-note {{the place involves a dereference of 'Struct *'}}
    .some(rel val) => void(val._0 = ()); // expected-error {{rel operand does not refer to an owned place}}
    _ => void(0);
  };
}

void take_mut_ref_base(Wrap<Struct> wrap) safe {
  match (mut (*^wrap)->field) { // expected-note {{the place involves a dereference of 'Struct *'}}
    .some(rel val) => void(val._0 = ()); // expected-error {{rel operand does not refer to an owned place}}
    _ => void(0);
  };
}

int main() safe { }
