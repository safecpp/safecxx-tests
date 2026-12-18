// Safe C++ slice types '[T; dyn]': an incomplete type with a run-time
// length. Pointers and borrows to a slice hold the address and the length;
// qualifiers on a slice apply to its elements, as for arrays; slices are
// distinct from arrays of unknown bound and do not decay; template
// arguments are deduced through them.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print -DPRINT %s | FileCheck %s

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

static_assert(sizeof([int; dyn]^) == 2 * sizeof(void *));
static_assert(sizeof([int; dyn]*) == 2 * sizeof(void *));
static_assert(sizeof(const [char; dyn]^) == 2 * sizeof(void *));
static_assert(alignof([int; dyn]^) == alignof(void *));
static_assert(sizeof([[int; 3]; dyn]*) == 2 * sizeof(void *));
static_assert(sizeof(int^) == sizeof(void *));

static_assert(same<const [int; dyn], [const int; dyn]>);
static_assert(same<const [int; dyn]^, [const int; dyn]^>);
static_assert(!same<[int; dyn], [const int; dyn]>);
static_assert(!same<[int; dyn], int[]>);
static_assert(!same<[int; dyn], [long; dyn]>);
static_assert(!__is_array([int; dyn]));
static_assert(!__is_complete_type([int; dyn]));

using S = [int; dyn];
template<class T> using Slice = [T; dyn];
static_assert(same<Slice<int>, S>);

struct HasSlicePointer {
  [int; dyn]* p;
  int x;
};
static_assert(sizeof(HasSlicePointer) == 3 * sizeof(void *));

template<class T> constexpr int deduce([T; dyn]*) { return sizeof(T); }
static_assert(deduce(([short; dyn]*)nullptr) == 2);
static_assert(deduce(([const double; dyn]*)nullptr) == 8);

template<class T> constexpr bool is_const_elem([T; dyn]*) {
  return same<T, const int>;
}
static_assert(is_const_elem((const [int; dyn]*)nullptr));

void take([int; dyn]^ s);
void take_const(const [int; dyn]^ s);
void take_ref(const [int; dyn]& s);

#ifndef PRINT
struct Incomplete; // expected-note {{forward declaration of 'Incomplete'}}
// A slice of an incomplete class can be named, as a pointer to one can;
// accessing an element needs the class complete.
[Incomplete; dyn]* incomplete_slice();
void errors() {
  [int; dyn] value; // expected-error {{variable has incomplete type '[int; dyn]'}}
  (void)sizeof([int; dyn]); // expected-error {{invalid application of 'sizeof' to an incomplete type '[int; dyn]'}}
  [int&; dyn]* refs; // expected-error {{'type name' declared as array of references of type 'int &'}}
  [Incomplete; dyn]* inc = incomplete_slice();
  (void)(*inc)[0]; // expected-error {{subscript of pointer to incomplete type 'Incomplete'}}
  [void; dyn]* v; // expected-error {{array has incomplete element type 'void'}}
  [[int; dyn]; dyn]* nested; // expected-error {{array has incomplete element type '[int; dyn]'}}
}
void by_value([int; dyn] s) {} // expected-error {{variable has incomplete type '[int; dyn]'}}
#endif

// CHECK: static_assert(sizeof([int; dyn] ^) == 2 * sizeof(void *));
// CHECK: static_assert(same<const [int; dyn], [const int; dyn]>);
// CHECK: [int; dyn] *p;
// CHECK: template<> constexpr int deduce<const double>([const double; dyn] *)
// CHECK: void take_ref(const [int; dyn] &s);
