// Tuple expressions: under safety '(a, b)' builds a tuple of the decayed
// element types, '(a, )' has one element and '(,)' none. 't.N' names
// element N, and '.0.1' (lexed as one number) walks nested tuples.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPRINT -Xclang -ast-print %s \
// RUN:   | FileCheck %s

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

constexpr int one = 1;

// Element types decay: arrays and functions become pointers, references
// and cv-qualifiers are dropped.
static_assert(same<decltype((1, 2.5)), (int, double)>);
static_assert(same<decltype((one, )), (int, )>);
static_assert(same<decltype((,)), ()>);
static_assert(same<decltype(("ab", 'c')), (const char *, char)>);
static_assert(same<decltype(((1, 2), 3)), ((int, int), int)>);

// Element access, nested access and constant evaluation.
constexpr (int, (double, char)) nested = (1, (2.5, 'x'));
static_assert(nested.0 == 1);
static_assert(nested.1.0 == 2.5);
static_assert(nested.1.1 == 'x');
static_assert((7, 8).1 == 8);
static_assert(((1, 2), 3).0.1 == 2);

struct S { (int, int) pair; };
constexpr S s { (3, 4) };
static_assert(s.pair.1 == 4);
constexpr const S *ps = &s;
static_assert(ps->pair.0 == 3);
static_assert(ps->pair.0 + ps->pair.1 == 7);

// Packs: the tuple of a pack, and a fold over the comma operator, which
// is still a fold. A parenthesised comma inside the fold's operand is a
// tuple, so a void element is an error there.
template<class... Ts>
constexpr auto pack(Ts... ts) { return (ts..., ); }
static_assert(same<decltype(pack(1, 'c')), (int, char)>);
static_assert(same<decltype(pack()), ()>);
static_assert(pack(5, 6).1 == 6);

template<class... Ts>
constexpr int count(Ts... ts) {
  int n = 0;
  ((mut n += ts), ...);
  return n;
}
static_assert(count(1, 2, 3) == 6);

#ifndef PRINT
template<class... Ts>
void void_element(Ts... ts) {
  ((ts, (void)0), ...); // expected-error {{tuple element 1 cannot have void type 'void'}} \
                        // expected-note {{in instantiation of template class '(int, void)' requested here}}
}
template void void_element(int); // expected-note {{in instantiation of function template specialization 'void_element<int>' requested here}}
#endif

// A dependent tuple expression is rebuilt at instantiation.
template<class T>
constexpr auto twice(T t) { return (t, t); }
static_assert(same<decltype(twice(1.5f)), (float, float)>);
static_assert(twice(9).1 == 9);

// Structured bindings over a tuple.
constexpr int sum() {
  auto [a, b, c] = (1, 2, 3);
  return a + b + c;
}
static_assert(sum() == 6);

// A plain parenthesised expression is not a tuple.
static_assert(same<decltype((one)), const int &>);

#ifndef PRINT
int bad_elements() {
  (int, int) t = (1, 2);
  t.2;      // expected-error {{no member named '2' in '(int, int)'}}
  t.0x1;    // expected-error {{expected unqualified-id}}
  int n = 0;
  n.0;      // expected-error {{member reference base type 'int' is not a structure or union}}
  return 0;
}
#endif

// CHECK: static_assert(same<decltype((,)), ()>);
// CHECK: constexpr (int, (double, char)) nested = (1, (2.5, 'x'));
// CHECK: static_assert(nested.1.0 == 2.5);
// CHECK: return (ts..., );
// CHECK: return (t, t);
