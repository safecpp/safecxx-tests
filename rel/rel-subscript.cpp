// An element of a local array at a constant index within the array's bounds
// is an owned place: it can be relocated or dropped, and the initialization
// analysis tracks it like a member. Writing an element that was relocated
// out re-initializes it, but arrays stay strict: an element is only written
// into an array that was initialized as a whole. Borrows of elements at
// different constant indices don't conflict.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-dump-mir %s \
// RUN:   2>/dev/null | FileCheck %s

#feature on safety

struct Pair {
  int x, y;
};

// CHECK-LABEL: mir relocate_elements
// CHECK: = move _{{[0-9]+}}[0];
// CHECK: = move _{{[0-9]+}}[2].y;
// CHECK: drop(_{{[0-9]+}}[1]);
void relocate_elements() {
  int a[3] = {1, 2, 3};
  int x = rel a[0];
  int y = a[1];  // Other elements stay initialized.
  int z = a[2];
  Pair p[3] = {};
  int py = rel p[2].y;
  int px = p[2].x;
  drp p[1];
  Pair p0 = p[0];
}

void use_after(int i) {
  int a[3] = {1, 2, 3};
  int x = rel a[1]; // expected-note {{'a[1]' relocated here}}
  int y = a[1]; // expected-error {{cannot use 'a[1]' of type 'int' after it was relocated}}

  int b[3] = {1, 2, 3};
  int x2 = rel b[1]; // expected-note {{'b[1]' relocated here}}
  int y2 = b[i]; // expected-error {{cannot use 'b' of type 'int[3]' after part of it was relocated}}

  int c[2] = {1, 2};
  int x3 = rel c[0];
  int x4 = rel c[1]; // expected-note {{'c[1]' relocated here}}
  const int (&r)[2] = c; // expected-error {{cannot use 'c' of type 'int[2]' after it was relocated}}
}

void maybe(bool b) {
  int a[2] = {1, 2};
  if (b)
    drp a[0]; // expected-note {{'a[0]' dropped here}}
  int x = a[0]; // expected-error {{cannot use 'a[0]' of type 'int' after it may have been dropped}}
}

void strict(bool b) {
  int a[2] = {1, 2};
  int x = rel a[0];
  a[0] = 5; // Re-initialized.
  const int (&ra)[2] = a;

  int c[2] = {1, 2};
  int x2 = rel c[0];
  int y2 = rel c[1];
  c[1] = 6;
  c[0] = 5;
  const int (&rc)[2] = c;

  int d[2]; // expected-note {{'d' declared here}}
  if (b)
    d[0] = 1; // expected-error {{cannot use uninitialized object 'd' of type 'int[2]'}}

  int u[2]; // expected-note {{'u' declared here}}
  u[0] = 1; // expected-error {{cannot use uninitialized object 'u' of type 'int[2]'}}

  int v[2] = {1, 2};
  v[1] = 3; // An initialized array's elements can be assigned.
}

void nested() {
  int m[2][2] = {{1, 2}, {3, 4}};
  int x = rel m[1][0]; // expected-note {{'m[1][0]' relocated here}}
  int y = m[1][1];
  int z = m[0][0];
  int w = m[1][0]; // expected-error {{cannot use 'm[1][0]' of type 'int' after it was relocated}}
}

void borrows() {
  int a[2] = {1, 2};
  int^ p = ^a[0];
  int^ q = ^a[1]; // Different elements.
  *p = 3;
  *q = 4;

  int b[2] = {1, 2};
  int^ r = ^b[0];
  int s = rel b[0]; // expected-error {{cannot relocate 'b[0]' while it is mutably borrowed}}
  *r = 1;           // expected-note@-2 {{mutable borrow of 'b[0]' created here}}
                    // expected-note@-1 {{borrow later used here}}
}
