// Semantic analysis of match expressions: patterns, guards, bindings and the
// result type. Bindings name the subobject they match, as structured
// bindings do; the operand is const unless it is mutable ('mut') or an
// rvalue.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   %s

#feature on safety

template <class T, class U> constexpr bool same = false;
template <class T> constexpr bool same<T, T> = true;

struct S {
  int i;
};

choice C {
  default a,
  b(int),
  c(S),
  r(int&),
};

choice Nested {
  x(C),
  y(long),
};

enum E { e1, e2, e3 };
enum class F : unsigned char { f1, f2 };

constexpr int Two = 2;

int tag(C c) {
  return match(c) {
    .a => 0;
    .b => 1;
    .c => 2;
    .r => 3;
  };
}

// A binding of the payload of a const operand is const; with 'mut' it is
// not. A reference payload binds the referenced object.
bool bindings(C c) {
  bool B1 = match(c) {
    .b(x) => same<decltype(x), const int>;
    .c(s) => same<decltype(s), const S>;
    .r(ref) => same<decltype(ref), int>;
    _ => true;
  };
  bool B2 = match(mut c) {
    .b(x) => same<decltype(x), int>;
    whole => same<decltype(whole), C>;
  };
  bool B3 = match(C::b(1)) {
    .b(x) => same<decltype(x), int>;
    _ => true;
  };
  return B1 && B2 && B3;
}

static_assert(same<decltype(match(1) { _ => 1; }), int>);
static_assert(same<decltype((match(1) { _ => 1; })), int>);

// Nested patterns, '@' bindings, or-patterns and guards. Each alternative of
// an or-pattern binds the same names to the same types.
long nested(Nested n) {
  return match(mut n) -> long {
    .x(.b(v @ 1)) => v;
    .x(.b(1 | 2 | (Two))) => 2;
    .x(.b(v) | .r(v)) if v > 3 => v;
    .x(.b(v) | .r(v)) => -v;
    .x(.c(s)) if (s.i) => s.i;
    .x(inner @ .c) => 5;
    .x(_) => 0;
    .y(l) => l;
  };
}

// Value patterns match integral and enumeration operands.
int values(int i, char ch, bool b, E e, F f) {
  int Sum = match(i) {
    0 => 0;
    -1 => 1;
    (Two) | 3 => 2;
    'a' => 3;
    _ => 4;
  };
  Sum += match(ch) { 'a' => 1; _ => 0; };
  Sum += match(b) { true => 1; false => 0; };
  Sum += match(e) { (e1) => 1; (E::e2) | (e3) => 2; _ => 3; };
  Sum += match(f) { (F::f1) => 1; (F::f2) => 2; };
  return Sum;
}

// Without a result type, the arms have the same type after decay; with one,
// each arm is converted to it.
void result_types(C c, const char *p) {
  auto V = match(c) { .a => 1; _ => throw 0; };
  static_assert(same<decltype(V), int>);
  match(c) { .a => (void)0; _ => (void)1; };
  static_assert(same<decltype(match(c) { _ => throw 0; }), void>); // expected-warning {{expression with side effects has no effect in an unevaluated context}}
  static_assert(same<decltype(match(c) { _ => "str"; }), const char *>);
  static_assert(same<decltype(match(c) -> long { .a => 1; _ => 'c'; }), long>);
  int I = 0;
  static_assert(same<decltype((match(c) -> int & { _ => mut I; })), int &>);
  static_assert(same<decltype(match(c) -> S { _ => S{1}; }), S>);
  long L = match(c) -> long { .b(x) => x; _ => 0; };
  (void)L;
  (void)p;
}

// The concise form is a bool.
bool concise(C c, int i) {
  bool B = match(c; .b(x) if x > 0);
  static_assert(same<decltype(match(c; .a)), bool>);
  return B || match(i; 1 | 2) || match(c; _);
}

// In a template the match is checked when it is instantiated.
template <class T> int generic(T t) {
  return match(t) {
    .b(x) => x;
    _ => 0;
  };
}
template <class T> T generic_value(T t) {
  return match(t) {
    (T(1)) => t;
    v => T(v + 1);
  };
}
template <int N> int generic_pattern(int i) {
  return match(i) {
    (N) => 1;
    _ => 0;
  };
}
int use_generic(C c) {
  return generic(c) + generic_value(3) + generic_value('a') +
         generic_pattern<4>(4);
}

// 'match' is an identifier where it doesn't begin a match expression.
int match(int x) { return x; }
int call_match() {
  int match = 1;
  return ::match(match);
}
