// Assigning over a constant-index element of an array of borrows does not
// end the borrows of that element taken on the previous loop iteration, so
// borrowing through it again is rejected.
//
// std2::box can't hold an incomplete type, so the recursive
// Option<Box<List<T>>> is a vector holding zero or one element, and
// Option::as_mut on it is a helper as_mut. A C++ template body is checked
// when it is instantiated, so each function is instantiated for int.
//
// Translated from rust-lang/rust tests/ui/nll/issue-62007-assign-const-index.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-mut, safecxx-slice, safecxx-std2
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
auto to_refs([List<T>^; 2] list) safe -> std2::vector<T^> {
  std2::vector<T^> result {};
  while (true) {
    mut result.push_back(^list[0]->value); // expected-error {{cannot mutably borrow 'list.__elems[0]->value' while it is mutably borrowed}} \
                                           // expected-note {{mutable borrow of 'list.__elems[0]->value' created here}} \
                                           // expected-note {{borrow later used here}}
    match(as_mut(^list[0]->next)) { // expected-error {{cannot mutably borrow 'list.__elems[0]->next' while it is mutably borrowed}} \
                                    // expected-note {{mutable borrow of 'list.__elems[0]->next' created here}} \
                                    // expected-note {{borrow later used here}}
      .some(n) => void(list[0] = n);
      .none => return result;
    };
  }
}

template auto to_refs<int>([List<int>^; 2] list) safe -> std2::vector<int^>; // expected-note {{in instantiation of function template specialization 'to_refs<int>' requested here}}

int main() safe { }
