// Binding modes in match patterns, with Circle's types: 'x' names the
// object with its declared type, '&x' as an lvalue reference, '^x' and
// '^const x' are borrows of it, 'cpy x' and 'rel x' are copies or
// relocations of it into a variable of the binding's own. Unlike Circle,
// a mutable operand outside the mutable context ('match(c)', not
// 'match(mut c)') is mutated only through 'mut': 'x' then names a mutable
// object that, like a variable, needs 'mut' to be mutated, and '^x' and
// '&x' are a shared borrow and a const reference.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s 2>/dev/null | FileCheck %s --check-prefix=PRINT
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump -Xclang -ast-dump-filter=dump_me %s 2>/dev/null | FileCheck %s --check-prefix=DUMP

#feature on safety

template<class T, class U> constexpr bool same = false;
template<class T> constexpr bool same<T, T> = true;
template<class T, class U> void expect() { static_assert(same<T, U>); }
template<class T> T set(T^ p, T v) { *p = v; return *p; }

choice C {
  default a,
  b(int),
  c(int),
};

void modes(C c) {
  match(mut c) {
    .b(x) => expect<decltype(x), int>();
    _ => (void)0;
  };
  match(mut c) {
    .b(&x) => expect<decltype(x), int &>();
    _ => (void)0;
  };
  match(mut c) {
    .b(^x) => expect<decltype(x), int^>();
    _ => (void)0;
  };
  match(mut c) {
    .b(^const x) => expect<decltype(x), const int^>();
    _ => (void)0;
  };
  match(mut c) {
    .b(cpy x) => expect<decltype(x), int>();
    _ => (void)0;
  };
  match(mut c) {
    .b(rel x) => expect<decltype(x), int>();
    _ => (void)0;
  };
}

// Outside the mutable context '^x' is a shared borrow and '&x' a const
// reference; 'x' keeps the declared type.
void const_operand(C c) {
  match(c) {
    .b(x) => expect<decltype(x), int>();
    _ => (void)0;
  };
  match(c) {
    .b(^x) => expect<decltype(x), const int^>();
    _ => (void)0;
  };
  match(c) {
    .b(&x) => expect<decltype(x), const int &>();
    _ => (void)0;
  };
  match(c) {
    .b(cpy x) => expect<decltype(x), int>();
    _ => (void)0;
  };
  const C k = c;
  match(k) {
    .b(x) => expect<decltype(x), const int>();
    _ => (void)0;
  };
}

// A plain binding is mutated like a variable: through 'mut' (or by an
// assignment operator, which needs no 'mut' under the explicit-mutation
// rule).
struct Counter { int n; void bump(self^) { ++self->n; } };
choice K { default none, some(Counter) };
void mutate(K k) {
  match(k) {
    .some(x) => mut x.bump();
    _ => (void)0;
  };
  match(k) {
    .some(x) => x.bump(); // expected-error {{calling non-const member function 'bump' requires the object in the mutable context}}
    _ => (void)0;
  };
}

// A binding of its own is a variable: it can be assigned, and a borrow
// binding can be reseated.
int assign(C c, int^ other) {
  int r1 = match(c) { .b(cpy x) => set(^x, 5); _ => 0; };
  // set<int ^> gives each int^ that T stands for a lifetime of its own, so
  // its result isn't tied to its argument's (see TASKS.md, template
  // argument lifetimes).
  int r2 = match(mut c) { .b(^x) => *set(^x, other); _ => 0; }; // expected-note {{in instantiation of function template specialization 'set<int ^>' requested here}}
  // expected-error@19 {{lifetime may not live long enough: the lifetime of 'p' must outlive the lifetime of the return value}}
  int r3 = match(mut c) { .b(^x) => mut set(x, 8); _ => 0; };
  return r1 + r2 + r3;
}

// Modes in nested, aggregate, '@' and or-patterns, in guards, and in
// templates.
struct Pair { int first; int second; };
choice P { default none, p(Pair), q(int, int) };

int nested(P p) {
  return match(p) {
    .p([^const f, cpy s]) if *f > s => *f;
    .q([^a, &b]) => *a + b;
    whole @ .none => 0;
    _ => 1;
  };
}

int or_pattern(C c) {
  return match(c) {
    .b(^const x) | .c(^const x) => *x;
    _ => 0;
  };
}

template<class T> int generic(T t) {
  return match(t) { .b(^const x) => *x; _ => 0; };
}
template int generic(C);

void dump_me(C c) {
  match(c) { .b(^const x) => (void)*x; _ => (void)0; };
}

void errors(C c) {
  match(mut c) {
    .b(^x) | .c(x) => (void)0; // expected-error {{'x' is bound to type 'int' here but to type 'int ^' in an earlier alternative of the or-pattern}}
    _ => (void)0;
  };
  match(c) {
    .b(cpy x) | .c(rel x) => (void)0; // expected-error {{'x' is bound with a different binding mode than in an earlier alternative of the or-pattern}} \
                                      // expected-note {{previous definition is here}}
    _ => (void)0;
  };
  match(c) {
    .b(^_) => (void)0; // expected-error {{expected identifier}}
    _ => (void)0;
  };
  match(c) {
    .b(& 1) => (void)0; // expected-error {{expected identifier}}
    _ => (void)0;
  };
}

// PRINT: .b(x) =>
// PRINT: .b(&x) =>
// PRINT: .b(^x) =>
// PRINT: .b(^const x) =>
// PRINT: .b(cpy x) =>
// PRINT: .b(rel x) =>
// PRINT: .p([^const f, cpy s]) if *f > s => *f;
// PRINT: .q([^a, &b]) => *a + b;
// PRINT: .b(^const x) | .c(^const x) => *x;

// DUMP: SafeCxxPattern {{.*}} <col:17, col:24> binding ^const Binding {{.*}} 'x' 'const int ^'
