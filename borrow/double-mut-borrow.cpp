// Two live mutable borrows of the same place are rejected by the borrow
// checker; a second borrow after the first is dead is accepted.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void conflicting() safe {
  int x = 1;
  int^ a = ^x; // expected-note {{mutable borrow of 'x' created here}}
  int^ b = ^x; // expected-error-re {{{{.*}}borrow{{.*}}}}
  *a = 2;
  // expected-note@-1 {{borrow later used here, through 'a'}}
}

void sequential() safe {
  int x = 1;
  int^ a = ^x;
  *a = 2;
  int^ b = ^x;
  *b = 3;
}
