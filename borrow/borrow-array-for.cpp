// A range-based for over a built-in array uses the array for as long as the
// loop runs: it can't be mutably borrowed across the loop.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int borrowed_across() safe {
  int arr[2] = {1, 2};
  int^ m = ^arr[0]; // expected-note {{mutable borrow of 'arr[0]' created here}}
  int n = 0;
  for (int e : arr) n += e; // expected-error {{cannot take a mutable address of 'arr' while it is mutably borrowed}}
  *m = 3; // expected-note {{borrow later used here, through 'm'}}
  return n;
}
