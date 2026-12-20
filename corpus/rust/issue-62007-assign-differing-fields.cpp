// Assigning to one field of a tuple of borrows (list.1) does not end the
// borrows taken through another field (list.0) on the previous loop
// iteration, so borrowing through list.0 again is rejected.
//
// std2::box can't hold an incomplete type, so the recursive
// Option<Box<List<T>>> is a vector holding zero or one element, and
// Option::as_mut on it is a helper as_mut. A C++ template body is checked
// when it is instantiated, so each function is instantiated for int.
//
// Translated from rust-lang/rust tests/ui/nll/issue-62007-assign-differing-fields.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-mut, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
struct List {
  T value;
  std2::vector<List<T>> next;
};

// Rust's Option::as_mut on the next field.
template<class T>
auto as_mut(std2::vector<List<T>>^ next) safe -> std2::optional<List<T>^> {
  if (next->size() == 0) return .none;
  return .some(^mut (*next)[0]);
}

template<class T>
auto to_refs/(a)((List<T>^/a, List<T>^/a) list) safe -> std2::vector<T^/a> {
  std2::vector<T^/a> result {};
  while (true) {
    mut result.push_back(^list.0->value); // expected-error {{cannot mutably borrow 'list.0->value' while it is mutably borrowed}} \
                                          // expected-note {{mutable borrow of 'list.0->value' created here}} \
                                          // expected-note {{borrow later used here}}
    match(as_mut(^list.0->next)) { // expected-error {{cannot mutably borrow 'list.0->next' while it is mutably borrowed}} \
                                   // expected-note {{mutable borrow of 'list.0->next' created here}} \
                                   // expected-note {{borrow later used here}}
      .some(n) => void(list.1 = n);
      .none => return result;
    };
  }
}

void instantiate/(a)((List<int>^/a, List<int>^/a) l) safe {
  std2::vector<int^> v = to_refs(rel l); // expected-note {{in instantiation of function template specialization 'to_refs<int>' requested here}}
}

int main() safe { }
