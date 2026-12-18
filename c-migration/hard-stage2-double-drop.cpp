// Hard C migration fixture, stage 2: the plainest form of the C program's
// "double-unref" bug, dropping one object twice with two `drp` statements,
// must not compile.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#include "Inputs/symtab-safe.h"

// The feature is per file: the header turned it on for itself only.
#feature on safety

void dropped_twice() safe {
  value made = .integer(1);
  std2::rc<value> v(rel made); // expected-note {{'v' declared here}}
  drp v;
  drp v; // expected-error {{cannot use uninitialized object 'v' of type 'std2::rc<value>'}}
}
