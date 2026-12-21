// The borrow checker skips a function with errors of its own, and one that
// uses a class an error left invalid, but still checks the other functions
// of the translation unit, as rustc checks each function whose types are
// correct. Moves name the place moved, and an array's elements are written
// as the array.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void use(const int^) safe;

void type_error() safe {
  int x = 1;
  int^ p = ^x;
  undeclared(); // expected-error {{use of undeclared identifier 'undeclared'}}
  // Not reported: this function has an error of its own.
  int y = x;
  use(p);
}

void checked() safe {
  int x = 1;
  int^ p = ^x; // expected-note {{mutable borrow of 'x' created here}}
  int y = x;   // expected-error {{cannot read 'x' while it is mutably borrowed}}
  use(p);      // expected-note {{borrow later used here, through 'p'}}
}

struct Broken {
  missing_type m; // expected-error {{unknown type name 'missing_type'}}
};

void uses_broken(Broken b) safe {
  int x = 1;
  int^ p = ^x;
  // Not reported: Broken is invalid.
  int y = x;
  use(p);
}

struct Pair {
  std2::box<int> a;
  std2::box<int> b;
};

void part_dropped(bool c, Pair p) safe {
  if (c) drp p.a; // expected-note {{'p.a' dropped here}}
  Pair q = rel p; // expected-error {{cannot use 'p' of type 'Pair' after it may have been dropped}}
}

void array_elements() safe {
  [int; 3] a; // expected-note {{'a' declared here}}
  int x = a[1]; // expected-error {{cannot use uninitialized object 'a[1]' of type 'int'}}
}

void array_borrowed() safe {
  [int; 3] a { 1, 2, 3 };
  int^ p = ^a[1]; // expected-note {{mutable borrow of 'a[1]' created here}}
  int x = a[1];   // expected-error {{cannot read 'a[1]' while it is mutably borrowed}}
  use(p);         // expected-note {{borrow later used here, through 'p'}}
}
