// A construct that the lowering the borrow checker works on does not follow
// is an unsafe operation: in a safe function it needs an unsafe-block, where
// its author answers for it. This is what keeps a statement or expression
// the checker has no case for from being accepted unchecked.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=checked -DCHECKED %s

#feature on safety

struct S { int a; int b; };

#ifdef CHECKED

// The statements inside a statement expression are checked like any others.
int statement_expression_checked() safe {
  int x = 1;
  const int^ r = ^const x; // checked-note {{shared borrow of 'x' created here}}
  int v = ({ x = 2; x + 1; }); // checked-error {{cannot write to 'x' while it is borrowed}}
  return *r + v; // checked-note {{borrow later used here, through 'r'}}
}

#else

// A member reached through a pointer to member is a place the checker can't
// name, so a borrow of it would not be a loan of 's'.
int pointer_to_member(S s) safe {
  int S::*pm = &S::a;
  int^ m = ^(s.*pm); // expected-error {{a construct that the borrow checker does not follow yet is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  s.a = 5;
  return *m;
}

int pointer_to_member_read(S s) safe {
  int S::*pm = &S::a;
  return s.*pm; // expected-error {{a construct that the borrow checker does not follow yet is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// The value of a statement expression is its last statement, so a borrow it
// carries is followed like any other.
int statement_expression_borrow() safe {
  int x = 1;
  const int^ r = ({ ^const x; }); // expected-note {{shared borrow of 'x' created here}}
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  return *r; // expected-note {{borrow later used here, through 'r'}}
}

// One whose value carries no lifetime is a value like any other, and the
// statements inside it are checked.
int statement_expression_value() safe {
  int x = 1;
  int v = ({ int t = x; t + 1; });
  return v;
}

// In an unsafe-block the construct is allowed.
int in_unsafe_block(S s) safe {
  int S::*pm = &S::a;
  unsafe { s.*pm = 3; }
  return s.a;
}

// A function that is not safe is not held to it.
int not_safe(S s) {
  int S::*pm = &S::a;
  return s.*pm;
}

#endif
