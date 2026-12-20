// Moving a payload out of an array element reached through an overloaded
// dereference is rejected.
//
// Rust's Deref and DerefMut impls are const and mutable operator*, and its
// auto-deref in wrap[0] is written (*wrap)[0]; (&mut wrap)[0] is
// (**^wrap)[0]. Rust's "if let Some(mut val) = ..." is a match with a
// moving binding and a fallback arm. NonCopy has a destructor so that, like
// the Rust struct, it is not copyable.
//
// Translated from rust-lang/rust tests/ui/borrowck/deref-index-pattern-ref-suggestion.rs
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
  const T^ operator*(const self^) safe { return ^const self->_0; }
  T^ operator*(self^) safe { return ^self->_0; }
};

struct NonCopy {
  () _0;
  ~NonCopy() safe { }
};

void take(Wrap<[std2::optional<NonCopy>; 1]> wrap) safe {
  match (mut (*wrap)[0]) { // expected-note {{the place involves a dereference of 'const [std2::optional<NonCopy>; 1] ^'}}
    .some(rel val) => void(val._0 = ()); // expected-error {{rel operand does not refer to an owned place}}
    _ => void(0);
  };
}

void take_mut_ref_base(Wrap<[std2::optional<NonCopy>; 1]> wrap) safe {
  match (mut (**^wrap)[0]) { // expected-note {{the place involves a dereference of 'const [std2::optional<NonCopy>; 1] ^'}}
    .some(rel val) => void(val._0 = ()); // expected-error {{rel operand does not refer to an owned place}}
    _ => void(0);
  };
}

int main() safe { }
