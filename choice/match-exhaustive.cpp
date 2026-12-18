// Exhaustiveness of match expressions. The unguarded arms must cover every
// value of the operand; the error shows a pattern they miss. A choice's
// alternatives, 'true'/'false' and a scoped enumeration's enumerators are
// complete sets; other integers and unscoped enumerations need '_' or a
// binding (as in Circle). Unlike Circle, missing cases inside payloads are
// found too. An arm that no value reaches gets a warning.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify \
// RUN:   %s

#feature on safety

choice C {
  default a,
  b(int),
  c(bool),
};

choice N {
  x(C),
  y,
};

enum E { e1, e2 };
enum class F { f1, f2, f3 };

int complete(C c, N n, bool b, F f, int i, E e) {
  int Sum = match(c) { .a => 1; .b => 2; .c => 3; };
  Sum += match(c) { .a | .b(_) => 1; .c(true) => 2; .c(false) => 3; };
  Sum += match(n) { .x(.a) => 1; .x(.b(_) | .c) => 2; .y => 3; };
  Sum += match(b) { true => 1; false => 0; };
  Sum += match(f) { (F::f1) => 1; (F::f2) | (F::f3) => 2; };
  Sum += match(i) { 0 => 0; v => v; };
  Sum += match(e) { (e1) => 1; _ => 2; };
  match(c) { .a => (void)0; _ => (void)1; };
  return Sum;
}

void incomplete(C c, N n, bool b, F f, int i, char ch, E e) {
  (void)match(c) { .a => 1; .b => 2; }; // expected-error {{match is not exhaustive: pattern '.c(_)' is not covered}}
  (void)match(c) { .a => 1; .b => 2; .c(true) => 3; }; // expected-error {{match is not exhaustive: pattern '.c(false)' is not covered}}
  (void)match(n) { .x(.a) => 1; .y => 2; }; // expected-error {{match is not exhaustive: pattern '.x(.b(_))' is not covered}}
  (void)match(n) { .x(.b(1)) => 1; .x(.a | .c) => 1; .y => 2; }; // expected-error {{match is not exhaustive: pattern '.x(.b(0))' is not covered}}
  (void)match(b) { true => 1; }; // expected-error {{match is not exhaustive: pattern 'false' is not covered}}
  (void)match(f) { (F::f1) => 1; (F::f3) => 3; }; // expected-error {{match is not exhaustive: pattern '(F::f2)' is not covered}}
  (void)match(i) { 0 => 0; 1 => 1; }; // expected-error {{match is not exhaustive: pattern '2' is not covered}}
  (void)match(ch) { 'a' => 0; }; // expected-error {{match is not exhaustive: pattern '0' is not covered}}
  (void)match(e) { (e1) => 1; (e2) => 2; }; // expected-error {{match is not exhaustive: pattern '_' is not covered}}
  match(c) { .a => (void)0; }; // expected-error {{match is not exhaustive: pattern '.b(_)' is not covered}}
}

void all_values(unsigned char u) {
  (void)match(u) {
    0 | 1 | 2 | 3 => 0;
    4 | 5 | 6 | 7 => 0;
  }; // expected-error@-3 {{match is not exhaustive: pattern '8' is not covered}}
  // Listing every value of the type is exhaustive.
  (void)match(u) {
#define R4(B) (B) | (B + 1) | (B + 2) | (B + 3)
#define R16(B) R4(B) | R4(B + 4) | R4(B + 8) | R4(B + 12)
#define R64(B) R16(B) | R16(B + 16) | R16(B + 32) | R16(B + 48)
    R64(0) | R64(64) => 0;
    R64(128) | R64(192) => 1;
  };
}

void guards(C c) {
  (void)match(c) {
    .a => 1;
    .b(x) if x > 0 => 2; // expected-note {{an arm with a guard does not count towards covering a pattern}}
    .c => 3;
  }; // expected-error@-4 {{match is not exhaustive: pattern '.b(_)' is not covered}}
  (void)match(c) {
    .b(x) if x > 0 => 1;
    _ => 0;
  };
}

void unreachable(C c, int i) {
  (void)match(c) {
    _ => 1;
    .a => 2; // expected-warning {{unreachable match arm: earlier arms cover every value its pattern matches}}
  };
  (void)match(c) {
    .b(_) => 1;
    .b(3) => 2; // expected-warning {{unreachable match arm}}
    .c(true) | .a => 3;
    .c(false) => 4;
    .c(_) => 5; // expected-warning {{unreachable match arm}}
  };
  (void)match(i) {
    1 | 2 => 1;
    2 => 2; // expected-warning {{unreachable match arm}}
    _ => 3;
  };
  // A guarded arm doesn't make later arms unreachable.
  (void)match(c) {
    _ if i > 0 => 1;
    _ => 2;
  };
}

// A dependent operand or pattern value is checked on instantiation.
template <class T> int generic(T t) {
  return match(t) { .a => 1; .b => 2; }; // expected-error {{match is not exhaustive: pattern '.c(_)' is not covered}}
}
template <int N> int generic_value(bool b) {
  return match(b) { (N == 1) => 1; }; // expected-error {{match is not exhaustive: pattern 'true' is not covered}}
}
int use(C c) {
  return generic(c) + // expected-note {{in instantiation of function template specialization 'generic<C>' requested here}}
         generic_value<0>(true); // expected-note {{in instantiation of function template specialization 'generic_value<0>' requested here}}
}

// The concise form is a test, so it needn't cover anything.
bool concise(C c) { return match(c; .a); }
