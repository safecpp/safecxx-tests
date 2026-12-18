// The guards of ref_cell keep the cell borrowed, and what they hand out
// keeps the guard borrowed; get_mut needs the cell to itself.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int read(const int^ p) safe { return *p; }

void guard_dropped_while_read() safe {
  std2::ref_cell<int> c(1);
  auto r = c.borrow();
  const int^ p = *r; // expected-note {{shared borrow of 'r' created here}}
  drp r; // expected-error {{cannot drop 'r' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void mut_guard_dropped_while_written() safe {
  std2::ref_cell<int> c(1);
  auto m = c.borrow_mut();
  int^ p = *mut m; // expected-note {{mutable borrow of 'm' created here}}
  drp m; // expected-error {{cannot drop 'm' while it is mutably borrowed}}
  *p = 2; // expected-note {{borrow later used here, through 'p'}}
}

void cell_moved_while_guarded() safe {
  std2::ref_cell<int> c(1);
  auto r = c.borrow(); // expected-note {{shared borrow of 'c' created here}}
  std2::ref_cell<int> moved = rel c; // expected-error {{cannot relocate 'c' while it is borrowed}}
  read(*r); // expected-note {{borrow later used here, through 'r'}}
}

void cell_dropped_while_guarded() safe {
  std2::ref_cell<int> c(1);
  auto m = c.try_borrow_mut(); // expected-note {{shared borrow of 'c' created here}}
  drp c; // expected-error {{cannot drop 'c' while it is borrowed}}
  bool held = m.is_some(); // expected-note {{borrow later used here, through 'm'}}
}

void get_mut_while_guarded() safe {
  std2::ref_cell<int> c(1);
  auto r = c.borrow(); // expected-note {{shared borrow of 'c' created here}}
  *mut c.get_mut() = 2; // expected-error {{cannot mutably borrow 'c' while it is borrowed}}
  read(*r); // expected-note {{borrow later used here, through 'r'}}
}

void get_mut_borrow_is_exclusive() safe {
  std2::ref_cell<int> c(1);
  int^ p = mut c.get_mut(); // expected-note {{mutable borrow of 'c' created here}}
  auto r = c.borrow(); // expected-error {{cannot borrow 'c' while it is mutably borrowed}}
  *p = 2; // expected-note {{borrow later used here, through 'p'}}
}

void fine() safe {
  std2::ref_cell<int> c(1);
  {
    auto m = c.borrow_mut();
    *mut m = 2;
  }
  int x = read(*c.borrow());
  *mut c.get_mut() = x;
  std2::ref_cell<int> moved = rel c;
}
