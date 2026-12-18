// Initialization analysis: a use of a local that isn't definitely
// initialized is an error in a file with the safety feature, whether or not
// the function is safe (draft, "Relocation object model").
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void consume(int);
void out_param(int &out);
int read(const int^ p) safe;

void uninitialized() {
  int x; // expected-note {{'x' declared here}}
  consume(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
  consume(x); // reported once
}

void initialized_later() {
  int x;
  x = 1;
  consume(x);
}

void potentially(bool c) {
  int x; // expected-note {{'x' declared here}}
  if (c)
    x = 1;
  consume(x); // expected-error {{cannot use potentially uninitialized object 'x' of type 'int'}}
}

void both_branches(bool c) {
  int x;
  if (c)
    x = 1;
  else
    x = 2;
  consume(x);
}

void loop(int n) {
  int last; // expected-note {{'last' declared here}}
  for (int i = 0; i < n; ++i)
    last = i;
  consume(last); // expected-error {{cannot use potentially uninitialized object 'last' of type 'int'}}
}

// A variable declared in a loop body starts uninitialized on every
// iteration.
void per_iteration(int n) {
  for (int i = 0; i < n; ++i) {
    int x; // expected-note {{'x' declared here}}
    if (i == 0)
      x = 1;
    consume(x); // expected-error {{cannot use potentially uninitialized object 'x' of type 'int'}}
  }
}

struct Pair { int first; int second; };
void take(Pair);

// Trivial default construction leaves the object uninitialized; members
// can be initialized one at a time.
void partial() {
  Pair p; // expected-note 2 {{'p' declared here}}
  p.first = 1;
  consume(p.first);
  consume(p.second); // expected-error {{cannot use uninitialized object 'p.second' of type 'int'}}
  take(p); // expected-error {{cannot use partially initialized object 'p' of type 'Pair'}}
}

void member_by_member() {
  Pair p;
  p.first = 1;
  p.second = 2;
  take(p);
}

// A union has one state: writing any member initializes it.
struct Tagged { int tag; union { long l; double d; }; };
void unions() {
  Tagged t;
  t.tag = 0;
  t.l = 1;
  consume(t.l);
  Tagged u = t;
}

// An empty class has nothing to leave uninitialized.
struct Empty {};
void take_empty(Empty);
void empty() {
  Empty e;
  take_empty(e);
}

// Init-captures are members of the closure, initialized before the body.
int captures() {
  int x = 1;
  auto l = [k = x](int a) { return [j = k](int b) { return j + b; }; };
  return l(1)(2);
}

void zero_initialized() {
  Pair p{};
  take(p);
  Pair q = Pair();
  take(q);
}

// An uninitialized borrow, assigned before each use (draft, "Scope and
// liveness").
void borrow_assigned_later() safe {
  int^ ref;
  int x = 1;
  ref = ^x;
  int y = *ref;
}

void borrow_uninitialized() safe {
  const int^ ref; // expected-note {{'ref' declared here}}
  int y = *ref; // expected-error {{cannot use uninitialized object 'ref' of type 'const int ^'}}
}

// Borrowing an uninitialized object is a use.
void borrow_of_uninitialized() {
  int x; // expected-note {{'x' declared here}}
  read(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}

// Passing to a mutable legacy reference is an out-parameter: not a use, and
// the object counts as initialized afterwards.
void out_parameters() {
  int x;
  out_param(&x);
  consume(x);
}

void fill(int *buf);
// The address of an element of an owned array is an out-parameter too.
void buffers() {
  int buf[8];
  fill(&buf[0]);
  consume(buf[1]);
}

void arrays(int i) {
  int a[4]; // expected-note {{'a' declared here}}
  a[i] = 1; // expected-error {{cannot use uninitialized object 'a' of type 'int[4]'}}
  int b[4] = {};
  b[i] = 1;
  consume(b[i]);
}

// Parameters and non-local objects are initialized.
int global;
void params(int p) {
  static int s;
  consume(p + global + s);
}

// Errors don't stop the checking of later functions.
void after_errors() {
  int x; // expected-note {{'x' declared here}}
  consume(x); // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}

#feature off safety
// Not checked where the feature is off.
void legacy() {
  int x;
  consume(x);
}
