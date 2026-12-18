// A std2::file that was relocated, or dropped, can't be used again: the
// handle it held belongs to the new owner or is closed. With FILE* this is
// a use after fclose.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void take(std2::file f) safe;

void used_after_relocation(std2::file f) safe { // expected-note {{'f' declared here}}
  std2::file g = rel f;
  mut f.flush(); // expected-error {{cannot use uninitialized object 'f' of type 'std2::file'}}
}

void used_after_passing(std2::file f) safe { // expected-note {{'f' declared here}}
  take(rel f);
  mut f.write_text("late"); // expected-error {{cannot use uninitialized object 'f' of type 'std2::file'}}
}

void used_after_drop(std2::file f) safe { // expected-note {{'f' declared here}}
  drp f;
  mut f.flush(); // expected-error {{cannot use uninitialized object 'f' of type 'std2::file'}}
}

void relocated_twice(std2::file f) safe { // expected-note {{'f' declared here}}
  take(rel f);
  take(rel f); // expected-error {{cannot use uninitialized object 'f' of type 'std2::file'}}
}

// A borrow of a file keeps it from being closed.
void dropped_while_borrowed(std2::file f) safe {
  std2::file^ r = ^f; // expected-note {{mutable borrow of 'f' created here}}
  drp f; // expected-error {{cannot drop 'f' while it is mutably borrowed}}
  r.flush(); // expected-note {{borrow later used here, through 'r'}}
}

void fine(std2::file f) safe {
  mut f.flush();
  std2::file g = rel f;
  mut g.flush();
  take(rel g);
}
