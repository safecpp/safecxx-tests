// Aggregate patterns '[p, q, ...]' match the elements of a tuple, the
// elements of an array of known bound and the fields of an aggregate class,
// in order. A choice alternative with several payload types has a tuple
// payload, matched with '.a([x, y])'. Exhaustiveness treats an aggregate as
// a single constructor whose fields are its parts. (Values are checked by
// tuple-match-run.cpp: constant evaluation doesn't support match yet.)
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPRINT -Xclang -ast-print %s \
// RUN:   | FileCheck %s

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

// The examples of libsafecxx/test/match_test.cxx.
int func((int, int) tup) {
  const int c = 5;
  return match(tup) {
    [4    , y]           => 200 + y;
    [(c)  , y]           => 300 + y;
    [x @ 2, y]           => 300 + x + y;
    [x    , y] if(x > y) => 400 + x + y;
    [x    , y]           => 500 + x + y;
  };
}

// Nested tuples.
int nested(((int, char), bool) t) {
  return match(t) {
    [[0, c], true] => (int)c;
    [[n, _], b] => b ? n : -n;
  };
}

// Aggregate classes and arrays.
struct Point { int x; int y; };
int quadrant(Point p) {
  return match(p) {
    [0, 0] => 0;
    [x, y] if (x > 0 && y > 0) => 1;
    _ => 2;
  };
}

int first_nonzero(const int (&a)[3]) {
  return match(a) {
    [0, 0, z] => z;
    [0, y, _] => y;
    [x, _, _] => x;
  };
}

// Multiple payloads are a tuple payload.
choice Shape {
  circle(double),
  rect(int, int),
  empty,
};
static_assert(sizeof(Shape) == 16);

int area(Shape s) {
  return match(s) {
    .circle(_) => -1;
    .rect([w, h]) => w * h;
    .empty => 0;
  };
}

template<class... Ts>
choice Many {
  some(Ts...),
  none,
};
static_assert(same<decltype(Many<int, char>::some((1, 'c'))), Many<int, char>>);

// Bindings name the elements, with the operand's qualifiers.
void binding_types((int, const char *) t) {
  match(t) {
    // A negative array size if a type is wrong.
    [i, s] => (void)sizeof(char[same<decltype(i), int> &&
                                        same<decltype(s), const char *>
                                    ? 1
                                    : -1]);
  };
}

// A dependent operand is checked at instantiation.
template<class T>
int second(T t) {
  return match(t) {
    [_, y] => y;
  };
}
int use_second() { return second((1, 2)) + second(Point{3, 4}); }

#ifndef PRINT
// Exhaustiveness.
int not_exhaustive((bool, bool) t) {
  return match(t) { // expected-error {{match is not exhaustive: pattern '[false, _]' is not covered}}
    [true, _] => 0;
  };
}
int not_exhaustive2((bool, bool) t) {
  return match(t) { // expected-error {{match is not exhaustive: pattern '[true, false]' is not covered}}
    [false, _] => 0;
    [_, true] => 1;
  };
}
int exhaustive((bool, bool) t) {
  return match(t) {
    [false, _] => 0;
    [true, false] => 1;
    [_, true] => 2;
  };
}
int not_exhaustive_payload(Shape s) {
  return match(s) { // expected-error {{match is not exhaustive: pattern '.rect(_)' is not covered}}
    .circle(_) => 0;
    .empty => 0;
  };
}
int unreachable((bool, int) t) {
  return match(t) {
    [_, x] => x;
    [true, 0] => 0; // expected-warning {{unreachable match arm: earlier arms cover every value its pattern matches}}
  };
}

// Errors.
struct Base { int b; };
struct Derived : Base { int d; };
struct Anon { union { int i; float f; }; };
struct Private { private: int p; public: int q; };
void errors((int, int) t, int i, Derived d, Anon a, Private p) {
  (void)match(t) { [x] => 0; _ => 1; }; // expected-error {{aggregate pattern has 1 element, but a value of type '(int, int)' has 2}}
  (void)match(t) { [x, y, z] => 0; _ => 1; }; // expected-error {{aggregate pattern has 3 elements, but a value of type '(int, int)' has 2}}
  (void)match(i) { [x] => 0; }; // expected-error {{an aggregate pattern cannot match a value of type 'int'}}
  (void)match(d) { [x, y] => 0; }; // expected-error {{an aggregate pattern cannot match 'Derived', which has a base class}}
  (void)match(a) { [x] => 0; }; // expected-error {{an aggregate pattern cannot match 'Anon', which has an anonymous struct or union member}}
  (void)match(p) { [x, y] => 0; }; // expected-error {{an aggregate pattern cannot match a value of type 'Private'}}
  (void)match(t) { [x, _, _, ..] => 0; _ => 1; }; // expected-error {{aggregate pattern needs at least 3 elements, but a value of type '(int, int)' has 2}}
  (void)match(t) { [x, x] => 0; }; // expected-error {{'x' is bound more than once in the same pattern}}
}
#endif

// CHECK: [4, y] => 200 + y;
// CHECK: [(c), y] => 300 + y;
// CHECK: [x @ 2, y] => 300 + x + y;
// CHECK: {{\[\[}}0, c], true] => (int)c;
// CHECK: .rect([w, h]) => w * h;
