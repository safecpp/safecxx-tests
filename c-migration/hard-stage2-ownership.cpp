// Hard C migration fixture, stage 2: the ownership bugs of the C program's
// hand-kept reference count do not compile against Inputs/symtab-safe.h.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#include "Inputs/symtab-safe.h"

// The feature is per file: the header turned it on for itself only.
#feature on safety

// [4] "double-unref": one reference given away twice. In C, define took over
// the caller's reference by convention, and a second call with the same
// pointer freed the value twice. Here giving the reference away is `rel`,
// after which the variable holds nothing.
void given_twice() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen);
  value made = .integer(1);
  std2::rc<value> v(rel made);
  (void)define(^t, "a", rel v); // expected-note {{'v' relocated here}}
  (void)define(^t, "b", rel v); // expected-error {{cannot use 'v' of type 'std2::rc<value>' after it was relocated}}
}

// Accepted: a second owner is a second reference, made with `cpy`, and each
// is released when its owner goes.
void shared_by_two() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen);
  value made = .integer(1);
  std2::rc<value> v(rel made);
  (void)define(^t, "a", cpy v);
  (void)define(^t, "b", rel v);
}

// A value that has been given away can't be read either.
long read_after_give() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen);
  value made = .integer(1);
  std2::rc<value> v(rel made);
  (void)define(^t, "a", rel v); // expected-note {{'v' relocated here}}
  return weight(*v); // expected-error {{cannot use 'v' of type 'std2::rc<value>' after it was relocated}}
}
