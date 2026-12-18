// Borrow conflicts: accesses checked against the loans in scope.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void f(int);

// Exclusivity: a mutable borrow excludes every other access while it is in
// use; shared borrows exclude writes.
void two_mutable(int x) {
  int^ a = ^x;  // expected-note {{mutable borrow of 'x' created here}}
  int^ b = ^x;  // expected-error {{cannot mutably borrow 'x' while it is mutably borrowed}}
  *a = 2;
  // expected-note@-1 {{borrow later used here, through 'a'}}
}

void shared_then_mutable(int x) {
  const int^ a = ^const x;  // expected-note {{shared borrow of 'x' created here}}
  int^ b = ^x;              // expected-error {{cannot mutably borrow 'x' while it is borrowed}}
  f(*a);
  // expected-note@-1 {{borrow later used here, through 'a'}}
}

void mutable_then_shared(int x) {
  int^ a = ^x;              // expected-note {{mutable borrow of 'x' created here}}
  const int^ b = ^const x;  // expected-error {{cannot borrow 'x' while it is mutably borrowed}}
  *a = 1;
  // expected-note@-1 {{borrow later used here, through 'a'}}
}

void two_shared(int x) {
  const int^ a = ^const x;
  const int^ b = ^const x;
  f(*a + *b);
}

void write_while_shared(int x) {
  const int^ r = ^const x;  // expected-note {{shared borrow of 'x' created here}}
  x = 2;                    // expected-error {{cannot write to 'x' while it is borrowed}}
  f(*r);
  // expected-note@-1 {{borrow later used here, through 'r'}}
}

void read_while_mutable(int x) {
  int^ a = ^x;  // expected-note {{mutable borrow of 'x' created here}}
  int y = x;    // expected-error {{cannot read 'x' while it is mutably borrowed}}
  *a = y;
  // expected-note@-1 {{borrow later used here, through 'a'}}
}

// Non-lexical: a borrow that is no longer used doesn't conflict.
void sequential(int x) {
  int^ a = ^x;
  *a = 2;
  int^ b = ^x;
  *b = 3;
  x = 4;
}

// Overwriting a borrow ends its loan.
void reassigned(int x, int y) {
  int^ a = ^x;
  a = ^y;
  x = 3;
  *a = 1;
}

// Disjoint fields don't overlap; a field and its struct do.
struct Pair { int first; int second; };

void disjoint_fields(Pair p) {
  int^ a = ^p.first;
  int^ b = ^p.second;
  *a = 1;
  *b = 2;
}

void field_and_whole(Pair p) {
  int^ a = ^p.first;  // expected-note {{mutable borrow of 'p.first' created here}}
  Pair q = p;         // expected-error {{cannot read 'p' while it is mutably borrowed}}
  *a = 1;
  // expected-note@-1 {{borrow later used here, through 'a'}}
}

// A reborrow through a borrow is a loan of the borrow's referent: using
// the original borrow while the reborrow is in use conflicts.
void reborrow(int x) {
  int^ a = ^x;
  int^ b = ^*a;  // expected-note {{mutable borrow of '*a' created here}}
  *a = 3;        // expected-error {{cannot write to '*a' while it is mutably borrowed}}
  *b = 4;
  // expected-note@-1 {{borrow later used here, through 'b'}}
}

void reborrow_sequential(int x) {
  int^ a = ^x;
  int^ b = ^*a;
  *b = 4;
  *a = 3;
}

// The draft's "Scope and liveness" example: y goes out of scope while ref,
// which still refers to it, is used afterwards; x does not.
void scope_and_liveness() {
  int^ ref;
  {
    int x = 1;
    ref = ^x;
    f(*ref);

    int y = 2;
    ref = ^y;  // expected-note {{mutable borrow of 'y' created here}}
    f(*ref);
  }            // expected-error {{'y' goes out of scope while it is still borrowed}}
  f(*ref);
  // expected-note@-1 {{borrow later used here, through 'ref'}}
}

// The draft's get_x/get_y example: the result of get_y borrows from its
// second argument.
auto get_x/(a, b)(const int^/a x, const int^/b y) -> const int^/a {
  return x;
}
auto get_y/(a, b)(const int^/a x, const int^/b y) -> const int^/b {
  return y;
}

void called_functions() {
  const int^ ref1;
  const int^ ref2;
  int x = 1;
  {
    int y = 2;
    ref1 = get_x(x, y);
    ref2 = get_y(x, y);  // expected-note {{shared borrow of 'y' created here}}
  }                      // expected-error {{'y' goes out of scope while it is still borrowed}}
  int val1 = *ref1;
  int val2 = *ref2;
  // expected-note@-1 {{borrow later used here, through 'ref2'}}
}

// Loops: a loan used on the next iteration is in scope at the loop head.
void loop_ok(bool c, int x) {
  while (c) {
    int^ a = ^x;
    *a = 1;
  }
}

void loop_conflict(bool c, int x) {
  const int^ r = ^const x;  // expected-note {{shared borrow of 'x' created here}}
  while (c) {
    f(*r);
    // expected-note@-1 {{borrow later used here, through 'r'}}
    x = 1;                  // expected-error {{cannot write to 'x' while it is borrowed}}
  }
}

// Calling a non-const member function takes a mutable address of the
// object.
struct Counter {
  int n;
  void inc() { ++n; }
  int get() const { return n; }
};

void method_while_borrowed(Counter c) {
  const int^ r = ^const c.n;  // expected-note {{shared borrow of 'c.n' created here}}
  mut c.inc();                // expected-error {{cannot take a mutable address of 'c' while it is borrowed}}
  f(*r);
  // expected-note@-1 {{borrow later used here, through 'r'}}
}

void const_method_while_shared(Counter c) {
  const int^ r = ^const c.n;
  f(c.get() + *r);
}

// Reading a mutable borrow as a value reborrows what it refers to, as in
// Rust: `int^ b = a;` is `^*a`. The original is usable again once the
// reborrow is no longer used, but not while it is. Circle copies the
// borrow here instead, leaving two usable mutable borrows of one object;
// that is a deliberate difference.
void g(int^ p) safe;

void reborrow_on_copy(int^ a) safe {
  int^ b = a;  // expected-note {{mutable borrow of '*a' created here}}
  *a = 2;      // expected-error {{cannot write to '*a' while it is mutably borrowed}}
  *b = 1;
  // expected-note@-1 {{borrow later used here, through 'b'}}
}

void reborrow_on_copy_ends(int^ a) safe {
  int^ b = a;
  *b = 1;
  *a = 2;
  g(a);
  g(a);
}

// Converting a mutable borrow to a shared one reborrows shared: reading
// through the original stays allowed, writing doesn't.
void shared_reborrow(int^ m) {
  const int^ s = m;  // expected-note {{shared borrow of '*m' created here}}
  int y = *m;
  *m = y;            // expected-error {{cannot write to '*m' while it is borrowed}}
  f(*s);
  // expected-note@-1 {{borrow later used here, through 's'}}
}
