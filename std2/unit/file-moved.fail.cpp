// A std2::file that was relocated, or dropped, can't be used again: the
// handle it held belongs to the new owner or is closed. With FILE* this is
// a use after fclose.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void take(std2::file f) safe;

void used_after_relocation(std2::file f) safe {
  std2::file g = rel f; // expected-note {{'f' relocated here}}
  (void)mut f.flush(); // expected-error {{cannot use 'f' of type 'std2::file' after it was relocated}}
}

void used_after_passing(std2::file f) safe {
  take(rel f); // expected-note {{'f' relocated here}}
  (void)mut f.write_text("late"); // expected-error {{cannot use 'f' of type 'std2::file' after it was relocated}}
}

void used_after_drop(std2::file f) safe {
  drp f; // expected-note {{'f' dropped here}}
  (void)mut f.flush(); // expected-error {{cannot use 'f' of type 'std2::file' after it was dropped}}
}

void relocated_twice(std2::file f) safe {
  take(rel f); // expected-note {{'f' relocated here}}
  take(rel f); // expected-error {{cannot use 'f' of type 'std2::file' after it was relocated}}
}

// A borrow of a file keeps it from being closed.
void dropped_while_borrowed(std2::file f) safe {
  std2::file^ r = ^f; // expected-note {{mutable borrow of 'f' created here}}
  drp f; // expected-error {{cannot drop 'f' while it is mutably borrowed}}
  (void)r.flush(); // expected-note {{borrow later used here, through 'r'}}
}

void fine(std2::file f) safe {
  (void)mut f.flush();
  std2::file g = rel f;
  (void)mut g.flush();
  take(rel g);
}
