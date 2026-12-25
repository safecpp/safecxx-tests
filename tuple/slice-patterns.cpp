// Aggregate patterns on slices, and rest patterns '..': which patterns are
// accepted, the types of the bindings, exhaustiveness by length, and printing.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPRINT -Xclang -ast-print %s \
// RUN:   | FileCheck %s

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

void binding_types(const [int; dyn]^ s, [int; dyn]^ m, const [char; 4]^ a) safe {
  match(*s) {
    [x, ^r @ ..] => { static_assert(same<decltype(x), const int>);
                      static_assert(same<decltype(r), const [int; dyn]^>); }
    _ => {}
  };
  match(mut *m) {
    [^x, ^r @ .., ^const y] => { static_assert(same<decltype(x), int^>);
                                 static_assert(same<decltype(r), [int; dyn]^>);
                                 static_assert(same<decltype(y), const int^>); }
    [^const r @ ..] => { static_assert(same<decltype(r), const [int; dyn]^>); }
  };
  match(*a) {
    [.., ^r] => { static_assert(same<decltype(r), const char^>); }
  };
  match(*a) {
    [_, ^r @ ..] => { static_assert(same<decltype(r), const [char; dyn]^>); }
  };
  int c[3] = {1, 2, 3};
  match(c) {
    [_, r @ ..] => { static_assert(same<decltype(r), [int; dyn]>); }
  };
}
// CHECK: [x, ^r @ ..] =>
// CHECK: [^x, ^r @ .., ^const y] =>
// CHECK: [.., ^r] =>

#ifndef PRINT
// Every length must be covered.
int none(const [int; dyn]^ s) safe {
  return match(*s) { // expected-error {{match is not exhaustive: pattern '_' is not covered}}
  };
}
int empty(const [int; dyn]^ s) safe {
  return match(*s) { // expected-error {{match is not exhaustive: pattern '[]' is not covered}}
    [x, ..] => x;
  };
}
int two_or_more(const [int; dyn]^ s) safe {
  return match(*s) { // expected-error {{match is not exhaustive: pattern '[_, _, ..]' is not covered}}
    [] => 0;
    [x] => x;
  };
}
int gap(const [int; dyn]^ s) safe {
  return match(*s) { // expected-error {{match is not exhaustive: pattern '[_, _]' is not covered}}
    [] => 0;
    [x] => x;
    [_, _, x, ..] => x;
  };
}
int values(const [bool; dyn]^ s) safe {
  return match(*s) { // expected-error {{match is not exhaustive: pattern '[false, .., true]' is not covered}}
    [] | [_] => 0;
    [true, ..] => 1;
    [.., false] => 2;
  };
}
int one_bool(const [bool; dyn]^ s) safe {
  return match(*s) { // expected-error {{match is not exhaustive: pattern '[false]' is not covered}}
    [] => 0;
    [true, ..] => 1;
    [_, .., _] => 2;
  };
}
int covered(const [bool; dyn]^ s) safe {
  return match(*s) {
    [] => 0;
    [true, ..] => 1;
    [.., true] => 2;
    [false, .., false] => 3;
    [false] => 4;
  };
}
int array_ends(const [bool; 1000000]^ a) safe {
  return match(*a) { // expected-error {{match is not exhaustive: pattern '[false, .., true]' is not covered}}
    [true, ..] => 1;
    [.., false] => 2;
  };
}
int unreachable(const [int; dyn]^ s) safe {
  return match(*s) {
    [_, ..] => 0;
    [_, _] => 1; // expected-warning {{unreachable match arm: earlier arms cover every value its pattern matches}}
    [..] => 2;
    [] => 3; // expected-warning {{unreachable match arm: earlier arms cover every value its pattern matches}}
  };
}
int tuple_unreachable((int, int, bool) t) safe {
  return match(t) {
    [.., true] => 0;
    [_, .., false] => 1;
    [..] => 2; // expected-warning {{unreachable match arm: earlier arms cover every value its pattern matches}}
  };
}

struct S { int a, b; };
struct Incomplete;
template<class T> int bad(const T^ t) safe {
  return match(*t) { [_, _, _, ..] => 0; _ => 1; }; // expected-error {{aggregate pattern needs at least 3 elements, but a value of type 'const S' has 2}}
}
void errors(const [int; dyn]^ s, [int; 2] a, (int, int) t, int i, const [Incomplete; dyn]^ n) safe {
  (void)match(*s) { [.., x, ..] => 0; _ => 1; }; // expected-error {{an aggregate pattern can have only one '..'}}
  (void)match(*s) { [1 | ..] => 0; _ => 1; }; // expected-error {{'..' must be an element of its own in an aggregate pattern}}
  (void)match(*s) { [x @ y @ ..] => 0; _ => 1; }; // expected-error {{'..' must be an element of its own in an aggregate pattern}}
  (void)match(a) { [_, _, _, ..] => 0; }; // expected-error {{aggregate pattern needs at least 3 elements, but a value of type '[int; 2]' has 2}}
  (void)match(t) { [_, r @ ..] => 0; }; // expected-error {{'..' cannot be bound to a name in a pattern for '(int, int)'; only elements of an array or a slice can}}
  (void)match(*s) { [cpy r @ ..] => 0; }; // expected-error {{the elements '..' matches cannot be bound with 'cpy', because a slice has no size at compile time; borrow them with '^' or '^const'}}
  (void)match(rel a) { [rel r @ ..] => 0; }; // expected-error {{the elements '..' matches cannot be bound with 'rel'}}
  (void)match(i) { [..] => 0; }; // expected-error {{an aggregate pattern cannot match a value of type 'int'; it must be a tuple, an array of known bound, a slice or an aggregate class}}
  (void)match(*n) { [_, ..] => 0; _ => 1; }; // expected-error {{incomplete type}} expected-note@-13 {{forward declaration}}
  bad(^const S{1, 2}); // expected-note {{in instantiation of}}
  __slice_pattern_rest(*s, 5, 5); // expected-error {{'__slice_pattern_rest' is part of how slice patterns are compiled and cannot be called}}
}
#endif
