// Assigning to a struct, or to a field of it, while it or the field is
// borrowed is rejected.
//
// Rust's "q.x;" statements read the place; in C++ a discarded "(void)q->x"
// doesn't, so the uses are written as reads into a variable.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-assign-comp.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Point { int x; int y; };

void a() {
  Point p { 3, 4 };
  const Point^ q = ^const p; // expected-note {{shared borrow of 'p' created here}}
  p.x = 5;                   // expected-error {{cannot write to 'p.x' while it is borrowed}}
  int u = q->x;              // expected-note {{borrow later used here, through 'q'}}
}

void c() {
  Point p { 3, 4 };
  const int^ q = ^const p.y; // expected-note {{shared borrow of 'p.y' created here}}
  p = Point { 5, 7 };        // expected-error {{cannot write to 'p' while it is borrowed}}
  int u = *q;                // expected-note {{borrow later used here, through 'q'}}
}

void d() {
  Point p { 3, 4 };
  const int^ q = ^const p.y; // expected-note {{shared borrow of 'p.y' created here}}
  p.y = 5;                   // expected-error {{cannot write to 'p.y' while it is borrowed}}
  int u = *q;                // expected-note {{borrow later used here, through 'q'}}
}
