// A mutable address taken in unsafe code may be an out-parameter, so the
// object counts as initialized from there; in safe code the address can't
// be written through, so taking it reads the object. An element written by
// an assignment operator needs an array that was initialized as a whole, as
// a built-in assignment does.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void init(int* p);

int address_in_safe_code() safe {
  int x; // expected-note {{'x' declared here; initialize it in its declaration}}
  int* p = &x; // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
  return x;
}

int address_in_unsafe_block() safe {
  int x;
  unsafe { init(&x); }
  return x;
}

int address_in_legacy_code() {
  int x;
  init(&x);
  return x;
}

struct S { int v; };

int address_then_relocate() safe {
  S x; // expected-note {{'x' declared here}}
  (void)&x; // expected-error {{cannot use uninitialized object 'x' of type 'S'}}
  S y = rel x;
  return y.v;
}

struct D { int x; };

int element_of_uninitialized_array(unsigned long i) safe {
  [D; 4] a; // expected-note {{'a' declared here}}
  a[i] = D{1}; // expected-error {{cannot use uninitialized object 'a.__elems' of type 'D[4]'}}
  return a[0].x;
}

int element_of_initialized_array(unsigned long i) safe {
  [D; 4] a = {};
  a[i] = D{1};
  return a[0].x;
}

void element_of_dropped_array([D; 4] a, unsigned long i) safe {
  drp a; // expected-note {{'a' dropped here}}
  a[i] = D{1}; // expected-error {{cannot use 'a.__elems' of type 'D[4]' after it was dropped}}
}
