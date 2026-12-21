// Relocation and drop end an owned place: it is uninitialized afterwards
// until it is assigned again, and it can't be relocated or dropped while it
// is borrowed.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-dump-mir %s \
// RUN:   2>/dev/null | FileCheck %s

#feature on safety

struct Pair {
  int x, y;
};

// CHECK-LABEL: mir relocate
// CHECK: _2 = move _1;
int relocate(int i) safe {
  int j = rel i;
  return j;
}

// CHECK-LABEL: mir drop
// CHECK: drop(_1)
void drop(Pair p) safe {
  drp p;
}

int use_after_rel() safe {
  int i = 1;
  int j = rel i; // expected-note {{'i' relocated here}}
  return i + j; // expected-error {{cannot use 'i' of type 'int' after it was relocated}}
}

int use_after_drp() safe {
  Pair p{1, 2};
  drp p; // expected-note {{'p' dropped here}}
  return p.x; // expected-error {{cannot use 'p.x' of type 'int' after it was dropped}}
}

int reinitialized() safe {
  int i = 1;
  int j = rel i;
  i = 2;
  return i + j;
}

int conditional(bool c) safe {
  int i = 1;
  if (c) {
    int j = rel i; // expected-note {{'i' relocated here}}
    (void)j;
  }
  return i; // expected-error {{cannot use 'i' of type 'int' after it may have been relocated}}
}

int partial() safe {
  Pair p{1, 2};
  int x = rel p.x; // expected-note {{'p.x' relocated here}}
  int y = p.y;
  Pair q = p; // expected-error {{cannot use 'p' of type 'Pair' after part of it was relocated}}
  return x + y + q.x;
}

int in_loop() safe {
  int i = 1;
  int sum = 0;
  for (int n = 0; n < 2; ++n)
    sum = sum + rel i; // expected-error {{cannot use 'i' of type 'int' after it may have been relocated}} expected-note {{'i' relocated here}}
  return sum;
}

int relocate_while_borrowed() safe {
  int i = 1;
  const int^ b = ^const i; // expected-note {{shared borrow of 'i' created here}}
  int j = rel i; // expected-error {{cannot relocate 'i' while it is borrowed}}
  return *b + j; // expected-note {{borrow later used here, through 'b'}}
}

void drop_while_borrowed() safe {
  Pair p{1, 2};
  Pair^ b = ^p; // expected-note {{mutable borrow of 'p' created here}}
  drp p; // expected-error {{cannot drop 'p' while it is mutably borrowed}}
  b->x = 3; // expected-note {{borrow later used here, through 'b'}}
}

// A relocated borrow keeps its loan.
int relocate_borrow() safe {
  int i = 1;
  int^ b = ^i;
  int^ c = rel b;
  *c = 2;
  return i;
}
