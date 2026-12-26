// Borrow checking of binding modes: '^x' is a loan on the matched payload
// taken when the arm is entered, held in a variable of its own; 'cpy x' is
// independent of the operand; 'rel x' relocates the payload out of an owned
// operand.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

choice C {
  default a,
  b(int),
};

void g(int^, int);
void both(C^, int^);

void borrow_binding(C c) {
  match(mut c) {
    .b(^x) => g(x, match(c) { .b(y) => y; _ => 0; }); // expected-note 2 {{mutable borrow of 'c.b' created here}} \
                                                     // expected-error {{cannot read 'c' while it is mutably borrowed}} \
                                                     // expected-error {{cannot read 'c.b' while it is mutably borrowed}} \
                                                     // expected-note 2 {{borrow later used here}}
    _ => (void)0;
  };
}

void copy_binding(C c) {
  match(c) {
    .b(cpy x) => both(^c, ^x);
    _ => (void)0;
  };
}

struct S { int i; };
choice E {
  default none,
  some(S),
};

int relocate_binding(E e) {
  int i = match(e) { .some(rel s) => s.i; _ => 0; }; // expected-note {{'e.some' relocated here}}
  return i + match(e) { .some(t) => t.i; _ => 0; }; // expected-error {{cannot use 'e' of type 'E' after it may have been relocated}}
}
