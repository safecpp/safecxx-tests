// A match inspects its operand as rustc's fake read of a scrutinee does: the
// operand must have a value, but a borrow of the operand or of part of it
// conflicts only with the pattern tests and bindings that touch it. Reading
// a choice's tag conflicts with a mutable borrow of its payload, as rustc's
// read of a discriminant does. As in rustc, a conflict in a pattern test
// is reported at the operand, once per match.
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Y { int f0; int f1; };

void tuple_other_element() safe {
  (int, int) y = (1, 2);
  int^ a = match(mut y) -> int^ { [^a, _] => a; };
  int^ b = match(mut y) -> int^ { [_, ^b] => b; };
  *a += 1;
  *b += 1;
}

void struct_other_member() safe {
  Y y { 1, 2 };
  int^ a = match(mut y) -> int^ { [^a, _] => a; };
  int^ b = match(mut y) -> int^ { [_, ^b] => b; };
  *a += 1;
  *b += 1;
}

void wildcard_while_borrowed() safe {
  (int, int) y = (1, 2);
  (int, int)^ r = ^y;
  match(y) { _ => void(); };
  r->0 = 3;
}

void same_element() safe {
  (int, int) y = (1, 2);
  int^ a = match(mut y) -> int^ {
    [^a, _] => a; // expected-note {{mutable borrow of 'y.0' created here}}
  };
  int^ b = match(mut y) -> int^ {
    [^b, _] => b; // expected-error {{cannot mutably borrow 'y.0' while it is mutably borrowed}}
  };
  *a += 1; // expected-note {{borrow later used here, through 'a'}}
  *b += 1;
}

void test_of_borrowed_element() safe {
  (bool, bool) y = (false, true);
  bool^ r = ^y.1; // expected-note {{mutable borrow of 'y.1' created here}}
  match(y) { // expected-error {{cannot read 'y.1' while it is mutably borrowed}}
    [false, true] => void();
    [_, _] => void();
  };
  *r = false; // expected-note {{borrow later used here, through 'r'}}
}

choice C { a(int), b(int) };

void choice_tag_while_payload_borrowed() safe {
  C c = .a(1);
  int^ p = match(mut c) -> int^ {
    .a(^x) => x;
    .b(^x) => x; // expected-note {{mutable borrow of 'c.b' created here}}
  };
  match(c) { // expected-error {{cannot read 'c' while it is mutably borrowed}}
    .a(_) => void();
    .b(_) => void();
  };
  *p = 2; // expected-note {{borrow later used here, through 'p'}}
}

void choice_wildcard_while_payload_borrowed() safe {
  C c = .a(1);
  int^ p = match(mut c) -> int^ { .a(^x) => x; .b(^x) => x; };
  match(c) { _ => void(); };
  *p = 2;
}

void relocated_operand() safe {
  (int, int) y = (1, 2);
  (int, int) z = rel y; // expected-note {{'y' relocated here}}
  match(y) { _ => void(); }; // expected-error {{cannot use 'y' of type '(int, int)' after it was relocated}}
}
