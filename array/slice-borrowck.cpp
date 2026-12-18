// Borrow checking through slices: a slice borrow of an array borrows the
// whole array, and a borrow of a slice element keeps the slice borrow alive.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

using size_t = decltype(sizeof 0);
void f(int);
void g(const [int; dyn]^);

void ok([int; 3] a) {
  [int; dyn]^ s = ^a;
  mut (*s)[0] = 1;
  g(s);
  f(a[0]);
}

void read_while_sliced([int; 3] a) {
  [int; dyn]^ s = ^a; // expected-note {{mutable borrow of 'a' created here}}
  f(a[1]); // expected-error {{cannot read 'a.__elems[1]' while it is mutably borrowed}}
  mut (*s)[0] = 1; // expected-note {{borrow later used here, through 's'}}
}

void element_of_slice([int; dyn]^ s, [int; 3] a) {
  [int; dyn]^ t = ^a;
  int^ e = ^(*t)[0]; // expected-note {{mutable borrow}}
  g(t); // expected-error {{while it is mutably borrowed}}
  *e = 2; // expected-note {{borrow later used here, through 'e'}}
}

int^ first([int; dyn]^ s) { return ^(*s)[0]; }

void dangling_slice() {
  [int; dyn]^ s;
  {
    [int; 3] a {1, 2, 3};
    s = ^a; // expected-note {{mutable borrow of 'a' created here}}
  } // expected-error {{'a' goes out of scope while it is still borrowed}}
  f((*s)[0]); // expected-note {{borrow later used here, through 's'}}
}

void dangling_element() {
  int^ e;
  {
    [int; 2] a {1, 2};
    [int; dyn]^ s = ^a; // expected-note {{mutable borrow of 'a' created here}}
    e = ^(*s)[1];
  } // expected-error {{'a' goes out of scope while it is still borrowed}}
  f(*e); // expected-note {{borrow later used here, through 'e'}}
}

// Element borrows through a slice are not split by index.
void two_elements([int; dyn]^ s) {
  int^ x = ^(*s)[0]; // expected-note {{mutable borrow of '(*s)[...]' created here}}
  int^ y = ^(*s)[1]; // expected-error {{cannot mutably borrow '(*s)[...]' while it is mutably borrowed}}
  *x = 1; // expected-note {{borrow later used here, through 'x'}}
  *y = 2;
}

void sequential_elements([int; dyn]^ s) {
  int^ x = ^(*s)[0];
  *x = 1;
  int^ y = ^(*s)[1];
  *y = 2;
}

// An unchecked subscript is borrow checked like a checked one.
void unsafe_subscript([int; dyn]^ s) {
  int^ x = ^(*s)[0; unsafe]; // expected-note {{mutable borrow of '(*s)[...]' created here}}
  int^ y = ^(*s)[0]; // expected-error {{cannot mutably borrow '(*s)[...]' while it is mutably borrowed}}
  *x = 1; // expected-note {{borrow later used here, through 'x'}}
}
