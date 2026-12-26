// Borrow checking and initialization through match. The operand names the
// matched object (no reference of its own), and a binding names the payload
// it matches, so a borrow of a binding is a loan on the operand. Arms are
// branches: a variable initialized in some arms only is potentially
// uninitialized after the match.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Pair { int first; int second; };

choice C {
  default a,
  b(int),
  p(Pair),
};

void f(int);

// A borrow of a binding is a loan on the operand.
void borrow_binding(C c, int y) {
  int^ r = match(mut c) -> int^ {
    .b(x) => ^x; // expected-note 2 {{mutable borrow of 'c.b' created here}}
    _ => ^y;
  };
  f(match(c) { .b(x) => x; _ => 0; }); // expected-error {{cannot read 'c' while it is mutably borrowed}} \
                                       // expected-error {{cannot read 'c.b' while it is mutably borrowed}}
  *r = 1; // expected-note 2 {{borrow later used here, through 'r'}}
}

void write_while_borrowed(C c, int y) {
  const int^ r = match(c) -> const int^ {
    .p(q) => ^const q.second; // expected-note {{shared borrow of 'c.p.second' created here}}
    _ => ^const y;
  };
  c = .a; // expected-error {{cannot write to 'c' while it is borrowed}}
  f(*r); // expected-note {{borrow later used here, through 'r'}}
}

// Non-lexical: once the borrow is dead, the operand is free again.
void borrow_ends(C c, int y) {
  int^ r = match(mut c) -> int^ { .b(x) => ^x; _ => ^y; };
  *r = 1;
  c = .a;
}

// The match only inspects its operand, as rustc's fake read does: when no
// arm tests or binds anything, a borrow of the operand doesn't conflict.
void operand_inspected(C c) {
  C^ r = ^c;
  match(c) { _ => (void)0; };
  *r = .a;
}

// A test of the alternative reads the operand's tag.
void operand_tested(C c) {
  C^ r = ^c; // expected-note {{mutable borrow of 'c' created here}}
  match(c) { .a => (void)0; _ => (void)0; }; // expected-error {{cannot read 'c' while it is mutably borrowed}}
  *r = .a; // expected-note {{borrow later used here, through 'r'}}
}

void relocated_operand(C c) {
  C d = rel c; // expected-note {{'c' relocated here}}
  (void)match(c) { .a => 1; _ => 0; }; // expected-error {{cannot use 'c' of type 'C' after it was relocated}}
}

// A borrow of the operand taken in one arm conflicts with what later arms
// and the code after the match do only on the paths it is live on.
void arms_are_branches(C c, int y) {
  int^ r = ^y;
  match(mut c) {
    .b(x) => (void)(r = ^x);
    .p(q) => (void)(q.first = 1);
    .a => (void)0;
  };
  *r = 2;
}

int init_in_every_arm(C c) {
  int v;
  match(c) {
    .b(x) => (void)(v = x);
    _ => (void)(v = 0);
  };
  return v;
}

int init_in_some_arms(C c) {
  int v; // expected-note {{'v' declared here}}
  match(c) {
    .b(x) => (void)(v = x);
    _ => (void)0;
  };
  return v; // expected-error {{cannot use potentially uninitialized object 'v' of type 'int'}}
}

// A guard that fails goes on to the next arm.
int guard_branches(C c) {
  int v; // expected-note {{'v' declared here}}
  match(c) {
    .b(x) if (v = x) > 0 => (void)0;
    _ => (void)0;
  };
  return v; // expected-error {{cannot use potentially uninitialized object 'v' of type 'int'}}
}

// A borrow through `self^` reborrows `*self`, so it can be returned with
// self's lifetime.
choice Opt {
  default none,
  some(int);

  int^ get(self^) {
    return match(mut *self) -> int^ {
      .some(x) => ^x;
      .none => throw 0;
    };
  }
};

int^ dangling(C c, int^ p) {
  // The return leaves c's scope with the loan still in scope.
  return match(mut c) -> int^ { // expected-error {{'c' goes out of scope while it is still borrowed}}
    .b(x) => ^x; // expected-note {{mutable borrow of 'c.b' created here}}
    _ => p;
  };
}

// An or-pattern's binding is a loan on whichever payload matched.
choice D {
  default n,
  i(int),
  j(int),
};

void or_binding(D d, int y) {
  int^ r = match(mut d) -> int^ {
    .i(x) | .j(x) => ^x; // expected-note {{mutable borrow of 'd.j' created here}}
    _ => ^y;
  };
  d = .n; // expected-error {{cannot write to 'd' while it is mutably borrowed}}
  *r = 1; // expected-note {{borrow later used here, through 'r'}}
}

// A binding of an owned operand is an owned place: its payload can be
// relocated out, after which the operand is partially initialized.
struct S { int i; };
choice E {
  default none,
  some(S),
};

S take(E e) {
  return match(e) -> S {
    .some(s) => rel s;
    .none => S{0};
  };
}

int use_after_take(E e) {
  S s = match(mut e) -> S {
    .some(x) => rel x; // expected-note {{'e.some' relocated here}}
    _ => S{0};
  };
  return match(e) { .some(y) => y.i; _ => 0; }; // expected-error {{cannot use 'e' of type 'E' after it may have been relocated}}
}

// A temporary operand lives until the end of the full-expression, so a
// borrow of its payload can't outlive the statement.
C make();
void temporary_operand(int y) {
  int^ r = match(make()) -> int^ { // expected-error {{a temporary goes out of scope while it is still borrowed}}
    .b(x) => ^x; // expected-note {{mutable borrow of a temporary created here}}
    _ => ^y;
  };
  *r = 1; // expected-note {{borrow later used here, through 'r'}}
}

int temporary_operand_used_in_statement() {
  return *match(make()) -> int^ { .b(x) => ^x; _ => throw 0; } + 1;
}

// Errors from Sema stop the borrow checker for the functions after them, so
// these come last.
S take_through_borrow(E^ e) {
  return match(mut *e) -> S { // expected-note {{an owned place is a local variable or parameter, or a subobject of one; the place involves a dereference of 'E ^'}}
    .some(x) => rel x; // expected-error {{rel operand does not refer to an owned place}}
    _ => S{0};
  };
}

S take_or(D d) {
  return S{match(d) -> int {
    .i(x) | .j(x) => rel x; // expected-error {{rel operand does not refer to an owned place}} \
                            // expected-note {{'x' is a structured binding}}
    _ => 0;
  }};
}
