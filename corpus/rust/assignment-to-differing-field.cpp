// Assigning to one field of a tuple of borrows does not end the borrows
// taken through another field on the previous loop iteration, directly or at
// the end of a chain of tuple and box projections.
//
// std2::box can't hold an incomplete type, so the recursive
// Option<Box<List<T>>> is a vector holding zero or one element, and
// Option::as_mut on it is a helper as_mut. A C++ template body is checked
// when it is instantiated, so each function is instantiated for int.
//
// Translated from rust-lang/rust tests/ui/nll/polonius/assignment-to-differing-field.rs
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
auto assignment_to_field_projection/(a)((List<T>^/a, List<T>^/a) list) safe
    -> std2::vector<T^/a> {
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

// Rust dereferences a Box as a place; here *mut on a box calls its
// operator*, which borrows the box itself for as long as the result lives.
// DIFFERS from rustc: rustc reports only the borrows of the value and next
// fields from the previous iteration; this compiler reports the borrows as
// borrows of the box list.0.0.0.0.0, and also rejects dropping list at the
// return while the box is borrowed, which rustc accepts because the loans go
// through the mutable borrow the box holds. Reduced:
// auto f/(a)(std2::box<int^/a> b) safe -> int^/a { return ^**mut b; }
template<class T>
auto assignment_through_projection_chain/(a)(
    (((((std2::box<List<T>^/a>, std2::box<List<T>^/a>),),),),) list) safe
    -> std2::vector<T^/a> {
  std2::vector<T^/a> result {};
  while (true) {
    mut result.push_back(^(*mut list.0.0.0.0.0)->value); // expected-error {{cannot mutably borrow 'list.0.0.0.0.0' while it is mutably borrowed}} \
                                                         // expected-note 3 {{mutable borrow of 'list.0.0.0.0.0' created here}} \
                                                         // expected-note {{borrow later used here}}

    match(as_mut(^(*mut list.0.0.0.0.0)->next)) { // expected-error {{cannot mutably borrow 'list.0.0.0.0.0' while it is mutably borrowed}} \
                                                  // expected-note {{borrow later used here}}
      .some(n) => void(*mut list.0.0.0.0.1 = n);
      .none => return result; // expected-error {{cannot drop 'list' while it is mutably borrowed}} \
                              // expected-note {{borrow later used here, through 'list'}}
    };
  }
}

void instantiate/(a)((List<int>^/a, List<int>^/a) l,
                     (((((std2::box<List<int>^/a>, std2::box<List<int>^/a>),),),),) m) safe {
  std2::vector<int^> v = assignment_to_field_projection(rel l); // expected-note {{in instantiation of function template specialization 'assignment_to_field_projection<int>' requested here}}
  std2::vector<int^> w = assignment_through_projection_chain(rel m); // expected-note {{in instantiation of function template specialization 'assignment_through_projection_chain<int>' requested here}}
}

int main() safe { }
