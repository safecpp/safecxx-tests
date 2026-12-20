// Mutable borrows of array elements conflict with live shared borrows of
// the same elements, counted from the front or from the end, and with
// overlapping subslices.
//
// Rust's slice patterns "let [ref a, ref mut b, ..] = *s;" become one borrow
// per bound element, by its constant index; "ref x @ .." becomes
// std2::subslice. Rust's "&[a, b]" is a named array of shared borrows.
// Names Rust shadows in const_index_mixed get a "_b" suffix.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-slice-pattern-element-loan-array.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void nop(const [const int^; dyn]^ _s) safe { }
void nop_subslice(const [int; dyn]^ _s) safe { }

void const_index_err([int; 4]^ s) safe {
  const int^ first = ^const (*s)[0];
  const int^ second = ^const (*s)[1];  // expected-note {{shared borrow of 's->__elems[1]' created here}}
  int^ second2 = ^(*s)[1];             // expected-error {{cannot mutably borrow 's->__elems[1]' while it is borrowed}}
  int^ third = ^(*s)[2];
  [const int^; 4] refs { first, second, second2, third }; // expected-note {{borrow later used here, through 'second'}}
  nop(^const refs);
}

void const_index_from_end_err([int; 4]^ s) safe {
  const int^ fourth = ^const (*s)[0];
  const int^ third = ^const (*s)[1];   // expected-note {{shared borrow of 's->__elems[1]' created here}}
  const int^ first = ^const (*s)[3];
  int^ third2 = ^(*s)[1];              // expected-error {{cannot mutably borrow 's->__elems[1]' while it is borrowed}}
  [const int^; 4] refs { first, third, third2, fourth }; // expected-note {{borrow later used here, through 'third'}}
  nop(^const refs);
}

void const_index_mixed([int; 6]^ s) safe {
  const int^ from_end4 = ^const (*s)[2];   // expected-note {{shared borrow of 's->__elems[2]' created here}}
  const int^ from_end3 = ^const (*s)[3];   // expected-note {{shared borrow of 's->__elems[3]' created here}}
  const int^ from_end1 = ^const (*s)[5];
  int^ from_begin2 = ^(*s)[2];             // expected-error {{cannot mutably borrow 's->__elems[2]' while it is borrowed}}
  [const int^; 4] refs1 { from_begin2, from_end1, from_end3, from_end4 }; // expected-note {{borrow later used here, through 'from_end4'}}
  nop(^const refs1);
  int^ from_begin3 = ^(*s)[3];             // expected-error {{cannot mutably borrow 's->__elems[3]' while it is borrowed}}
  [const int^; 4] refs2 { from_begin3, from_end1, from_end3, from_end4 }; // expected-note {{borrow later used here, through 'from_end3'}}
  nop(^const refs2);
  const int^ from_begin0 = ^const (*s)[0];
  const int^ from_begin1 = ^const (*s)[1];
  const int^ from_begin3_b = ^const (*s)[3]; // expected-note {{shared borrow of 's->__elems[3]' created here}}
  int^ from_end3_b = ^(*s)[3];               // expected-error {{cannot mutably borrow 's->__elems[3]' while it is borrowed}}
  [const int^; 4] refs3 { from_begin0, from_begin1, from_begin3_b, from_end3_b }; // expected-note {{borrow later used here, through 'from_begin3_b'}}
  nop(^const refs3);
}

void const_index_and_subslice_err([int; 4]^ s) safe {
  const int^ first = ^const (*s)[0];  // expected-note {{shared borrow of 's->__elems[0]' created here}}
  const int^ second = ^const (*s)[1];
  [int; dyn]^ tail = std2::subslice<int>(^*s, 1, 4); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  [const int^; 2] refs { first, second };            // expected-note {{borrow later used here, through 'first'}}
  nop(^const refs);
  nop_subslice(tail);
}

void const_index_and_subslice_from_end_err([int; 4]^ s) safe {
  const int^ second = ^const (*s)[2]; // expected-note {{shared borrow of 's->__elems[2]' created here}}
  const int^ first = ^const (*s)[3];
  [int; dyn]^ tail = std2::subslice<int>(^*s, 0, 3); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  [const int^; 2] refs { first, second };            // expected-note {{borrow later used here, through 'second'}}
  nop(^const refs);
  nop_subslice(tail);
}

void subslices_overlap([int; 4]^ s) safe {
  const [int; dyn]^ s1 = std2::subslice<const int>(^const *s, 1, 4); // expected-note {{shared borrow of '*s' created here}}
  [int; dyn]^ s2 = std2::subslice<int>(^*s, 0, 2);                   // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  nop_subslice(s1);                                                  // expected-note {{borrow later used here, through 's1'}}
  nop_subslice(s2);
}

int main() safe {
  [int; 4] v { 1, 2, 3, 4 };
  const_index_err(^v);
  const_index_from_end_err(^v);
  const_index_and_subslice_err(^v);
  const_index_and_subslice_from_end_err(^v);
  subslices_overlap(^v);
}
