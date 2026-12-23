// The parts of the slice and initializer_list interfaces that take the
// caller's word for a pointer or a count are not safe functions: safe code
// has to say `unsafe` to call them. Only the errors are checked.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

std::size_t from_raw_parts(const int* p) safe {
  const [int; dyn]^ s = std2::slice_from_raw_parts(p, 4); // expected-error {{calling 'slice_from_raw_parts<int>', which is not 'safe', is unsafe in a safe context}}
  return (*s)~length;
}

void advance(std2::initializer_list<int> list) safe {
  mut list.advance(1); // expected-error {{calling 'advance', which is not 'safe', is unsafe in a safe context}}
}

void write_through_shared(const [int; dyn]^ s) safe {
  s[0] = 1; // expected-error {{read-only variable is not assignable}}
}

// Sorting needs a mutable slice, which is said at the call.
void sort_through_shared(const std2::vector<int>^ v) safe {
  std2::sort(v.slice()); // expected-error {{no matching function for call to 'sort'}}
  // expected-note@*:* {{constraints not satisfied}} expected-note@*:* {{does not satisfy 'mutable_element'}}
  // expected-note@*:* {{evaluated to false}} expected-note@*:* {{requires 2 arguments, but 1 was provided}}
}
