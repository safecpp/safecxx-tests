// The result of a glvalue conditional operator is a borrow of the operand
// that was chosen: both operands stay loaned while the result is in use.
// Reading the result, or borrowing it shared, takes a shared loan; any other
// use (a mutable borrow, an assignment) takes a mutable one.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int mutable_borrow(bool c) safe {
  int x = 1, y = 2;
  int^ r = ^(c ? x : y); // expected-note {{mutable borrow of 'x' created here}} expected-note {{mutable borrow of 'y' created here}}
  x = 5; // expected-error {{cannot write to 'x' while it is mutably borrowed}}
  y = 6; // expected-error {{cannot write to 'y' while it is mutably borrowed}}
  return *r; // expected-note 2 {{borrow later used here, through 'r'}}
}

int shared_borrow(bool c) safe {
  int x = 1, y = 2;
  const int^ r = ^const (c ? x : y); // expected-note {{shared borrow of 'x' created here}}
  int v = x + y;
  int w = c ? x : y;
  x = 3; // expected-error {{cannot write to 'x' while it is borrowed}}
  return *r + v + w; // expected-note {{borrow later used here, through 'r'}}
}

int assigned_while_borrowed(bool c) safe {
  int x = 1, y = 2;
  const int^ s = ^const x; // expected-note {{shared borrow of 'x' created here}}
  (c ? x : y) = 9; // expected-error {{cannot mutably borrow 'x' while it is borrowed}}
  return *s; // expected-note {{borrow later used here, through 's'}}
}

int nested(bool c, bool d) safe {
  int x = 1, y = 2, z = 3;
  int^ r = ^(c ? x : (d ? y : z)); // expected-note {{mutable borrow of 'z' created here}}
  z = 4; // expected-error {{cannot write to 'z' while it is mutably borrowed}}
  return *r; // expected-note {{borrow later used here, through 'r'}}
}

struct pt { int a; int b; };
int members(bool c) safe {
  pt p{1, 2};
  int^ r = ^(c ? p.a : p.b); // expected-note {{mutable borrow of 'p.a' created here}}
  p.a = 3; // expected-error {{cannot write to 'p.a' while it is mutably borrowed}}
  return *r; // expected-note {{borrow later used here, through 'r'}}
}

// Uses that end before the operands are touched again are accepted.
int accepted(bool c) safe {
  int x = 1, y = 2;
  (c ? x : y) = 9;
  int^ r = ^(c ? x : y);
  *r = 4;
  x = 3;
  const int^ s = ^const x;
  int v = c ? x : y;
  return x + y + v + *s;
}
