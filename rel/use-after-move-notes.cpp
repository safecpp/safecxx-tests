// A use of a place that was relocated or dropped names the move, and points
// at every 'rel' and 'drp' that reaches the use. A place that is also
// uninitialized on some path keeps the uninitialized-object error, with the
// moves as extra notes.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Pair {
  int x, y;
};

int either(bool c) safe {
  Pair p{1, 2};
  if (c) {
    Pair q = rel p; // expected-note {{'p' relocated here}}
  } else {
    drp p; // expected-note {{'p' dropped here}}
  }
  return p.x; // expected-error {{cannot use 'p.x' of type 'int' after it was relocated or dropped}}
}

int two_moves(int n) safe {
  int i = 1;
  int j = 0;
  if (n > 0)
    j = rel i; // expected-note {{'i' relocated here}}
  else if (n < 0)
    j = rel i + 1; // expected-note {{'i' relocated here}}
  return i + j; // expected-error {{cannot use 'i' of type 'int' after it may have been relocated}}
}

int never_set_or_moved(bool c) safe {
  int i; // expected-note {{'i' declared here}}
  if (c) {
    i = 1;
    int j = rel i; // expected-note {{'i' relocated here}}
  }
  return i; // expected-error {{cannot use uninitialized object 'i' of type 'int'}}
}

int reassigned(bool c) safe {
  int i = 1;
  int j = rel i;
  i = 2;
  return i + j;
}
