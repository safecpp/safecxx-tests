// Tuple types: '(T, U)', '(T, )' and '()', the same types wherever they are
// written, as declaration, parameter, return, member, alias and template
// argument types and in casts and sizeof; pack expansions; deduction through
// them; layout matching Circle 226; and how they print.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPRINT -Xclang -ast-print %s | FileCheck %s

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

// CHECK: using T0 = ();
// CHECK: using T1 = (int, );
// CHECK: using T2 = (int, double);
// CHECK: using T3 = (((int, double), float), char);
using T0 = ();
using T1 = (int, );
using T2 = (int, double);
using T3 = (((int, double), float), char);

static_assert(same<T2, (int, double)>);
static_assert(same<T1, (int,)>);
static_assert(!same<T2, (double, int)>);
static_assert(!same<T1, int>);
static_assert(!same<T0, T1>);

// Layout: as Circle 226 lays them out. Empty elements take no space;
// other elements don't reuse each other's tail padding.
struct empty {};
static_assert(sizeof(T0) == 1);
static_assert(sizeof(T1) == 4);
static_assert(sizeof(T2) == 16);
static_assert(sizeof(T3) == 32);
static_assert(sizeof((int, empty)) == sizeof((int, )));
static_assert(sizeof(((int, char), char)) == 12);
static_assert(sizeof((char, double, char)) == 24);
static_assert(alignof((char, double)) == 8);

// A tuple is an aggregate with the special members its elements give it.
struct NonTrivial { NonTrivial(const NonTrivial&); };
static_assert(__is_aggregate(T2));
static_assert(__is_trivially_copyable(T3));
static_assert(!__is_trivially_copyable((int, NonTrivial)));
static_assert(__is_empty(T0));

// Pack expansions.
template<class... Ts> using Tup = (Ts..., );
static_assert(same<Tup<int, char>, (int, char)>);
static_assert(same<Tup<int>, (int, )>);
static_assert(same<Tup<>, ()>);
template<class... Ts> using Pairs = ((Ts, Ts)..., );
static_assert(same<Pairs<int, char>, ((int, int), (char, char))>);
template<class... Ts> using Prefixed = (bool, Ts...);
static_assert(same<Prefixed<int, char>, (bool, int, char)>);

// Deduction through tuple types, and casts to them.
template<class A, class B> constexpr bool first_is_int((A, B) *) {
  return same<A, int>;
}
static_assert(first_is_int(((int, char) *)nullptr));
static_assert(!first_is_int(((char, int) *)nullptr));
template<class... Ts> constexpr unsigned count((Ts..., ) *) {
  return sizeof...(Ts);
}
constexpr (int, char, bool) *p3 = nullptr;
static_assert(count(p3) == 3);
static_assert(count((() *)nullptr) == 0);

// Declarations.
// CHECK: (int, double) global;
// CHECK: (int, int) swap((int, int) p);
// CHECK: const (int, int) cpair{};
(int, double) global;
(int, int) swap((int, int) p);
struct S {
  (int, char) member;
  static (bool, ) flag;
  (int, int) get() const;
};
typedef (int, int) Pair;
const (int, int) cpair{};
static_assert(same<decltype(cpair), const (int, int)>);
template<class T> (T, T) twice(T);
static_assert(same<decltype(twice(1)), (int, int)>);
auto trailing() -> (int, double);
static_assert(same<decltype(trailing()), T2>);

void statements() {
  (int, double) local;
  const (char, char) *ptr = nullptr;
  static_assert(same<decltype(local), T2>);
  static_assert(same<decltype(ptr), const (char, char) *>);
}

// Tuple parameters in function types, and function types that are not
// tuples.
void (*fp)((int, int));
using F = void((int, int));
static_assert(same<decltype(fp), F *>);
using G = int(int, int);
static_assert(!same<G, int((int, int))>);
template<class> struct Fn;
Fn<int(int, int)> *fnp;
Fn<void((int, char))> *fnp2;
int (*fp2)(int, int);
static_assert(same<decltype(fp2), G *>);

// A parenthesized declarator-id is not a tuple type.
struct Ctor {
  (Ctor)(float);
  ((Ctor))(int, int);
};

// Types print as written.
#ifndef PRINT
(int, double) *bad1 = 1; // expected-error {{cannot initialize a variable of type '(int, double) *' with an rvalue of type 'int'}}
(int, ) *bad2 = 1;       // expected-error {{cannot initialize a variable of type '(int, ) *' with an rvalue of type 'int'}}
() *bad3 = 1;            // expected-error {{cannot initialize a variable of type '() *' with an rvalue of type 'int'}}
int bad4 = fp;           // expected-error {{cannot initialize a variable of type 'int' with an lvalue of type 'void (*)((int, int))'}}
int bad5 = p3;           // expected-error {{cannot initialize a variable of type 'int' with an lvalue of type '(int, char, bool) *const'}}
#endif
