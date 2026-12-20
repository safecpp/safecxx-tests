// Borrows handed out by box, rc and arc keep their owner borrowed: the
// owner can't be dropped, moved or changed while one is in use. `*b` and
// `b->` on a box are places, so their borrows name the value '*b'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int read(const int^ p) safe { return *p; }

void box_dropped_while_borrowed() safe {
  std2::box<int> b(1);
  const int^ p = b.borrow(); // expected-note {{shared borrow of 'b' created here}}
  drp b; // expected-error {{cannot drop 'b' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void box_moved_while_dereferenced() safe {
  std2::box<int> b(1);
  const int^ p = *b; // expected-note {{shared borrow of '*b' created here}}
  std2::box<int> moved = rel b; // expected-error {{cannot relocate 'b' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void box_written_while_read() safe {
  std2::box<int> b(1);
  const int^ p = *b; // expected-note {{shared borrow of '*b' created here}}
  *mut b = 2; // expected-error {{cannot write to '*b' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void box_two_writers() safe {
  std2::box<int> b(1);
  int^ p = mut b.borrow(); // expected-note {{mutable borrow of 'b' created here}}
  int^ q = mut b.borrow(); // expected-error {{cannot mutably borrow 'b' while it is mutably borrowed}}
  *p = 2; // expected-note {{borrow later used here, through 'p'}}
}

void box_arrow_keeps_borrow() safe {
  std2::box<std2::string> b(std2::string("x"));
  std2::string_view v = b->str(); // expected-note {{shared borrow of '*b' created here}}
  mut b->append("y"); // expected-error {{cannot mutably borrow '*b' while it is borrowed}}
  std::size_t n = v.size(); // expected-note {{borrow later used here, through 'v'}}
}

void rc_dropped_while_dereferenced() safe {
  std2::rc<int> r(1);
  const int^ p = *r; // expected-note {{shared borrow of 'r' created here}}
  drp r; // expected-error {{cannot drop 'r' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void rc_copied_while_written() safe {
  std2::rc<int> r(1);
  std2::optional<int^> w = mut r.get_mut(); // expected-note {{mutable borrow of 'r' created here}}
  std2::rc<int> second = cpy r; // expected-error {{cannot borrow 'r' while it is mutably borrowed}}
  match(rel w) { .some(p) => void(*p = 2); .none => void(); }; // expected-note {{borrow later used here, through 'w'}}
}

void arc_dropped_while_dereferenced() safe {
  std2::arc<int> a(1);
  const int^ p = *a; // expected-note {{shared borrow of 'a' created here}}
  drp a; // expected-error {{cannot drop 'a' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void arc_arrow_keeps_borrow() safe {
  std2::arc<std2::string> a(std2::string("x"));
  std2::string_view v = a->str(); // expected-note {{shared borrow of 'a' created here}}
  std2::arc<std2::string> moved = rel a; // expected-error {{cannot relocate 'a' while it is borrowed}}
  std::size_t n = v.size(); // expected-note {{borrow later used here, through 'v'}}
}

// Another owner keeps the value alive, but a borrow is tied to the owner it
// came through.
void rc_borrow_is_per_owner() safe {
  std2::rc<int> first(1);
  std2::rc<int> second = cpy first;
  const int^ p = *first; // expected-note {{shared borrow of 'first' created here}}
  drp first; // expected-error {{cannot drop 'first' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void fine() safe {
  std2::box<int> b(1);
  int x = read(b.borrow());
  *mut b = x + 1;
  std2::rc<int> r(1);
  int y = *r;
  drp r;
  std2::box<int> moved = rel b;
}
