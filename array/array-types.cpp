// Safe C++ array types '[T; N]': a distinct type from 'T[N]' with the same
// size and elements, copyable and assignable as a whole, subscripted like
// a builtin array, usable in templates (including deduction of T and N),
// and printed as written.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPRINT -Xclang -ast-print %s \
// RUN:   | FileCheck %s

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

static_assert(sizeof([int; 3]) == 12);
static_assert(alignof([double; 2]) == alignof(double));
static_assert(sizeof([[char; 2]; 3]) == 6);
static_assert(!same<[int; 3], int[3]>);
static_assert(same<[int; 3], [int; 1 + 2]>);
static_assert(!same<[int; 3], [int; 4]>);
static_assert(same<decltype([int; 2]{}[0]), int &&>);

constexpr unsigned long Four = 4;
using A4 = [char; Four];
static_assert(sizeof(A4) == 4);

// Element access, copy, assignment, aggregate init.
constexpr int sum([int; 3] a) { return a[0] + a[1] + a[2]; }
static_assert(sum({1, 2, 3}) == 6);

constexpr int copy_assign() {
  [int; 3] a {1, 2, 3};
  [int; 3] b = a;
  [int; 3] c = {};
  c = b;
  mut c[1] = 10;
  return a[1] + b[1] + c[1];
}
static_assert(copy_assign() == 14);

struct S { [int; 2] arr; (int, [char; 2]) t; };
constexpr S s { {1, 2}, (3, [char; 2]{'a', 'b'}) };
static_assert(s.arr[1] == 2 && s.t.1[0] == 'a');

constexpr [[int; 2]; 2] grid = {1, 2, 3, 4};
static_assert(grid[1][0] == 3);

// Templates: the element type and bound are deduced.
template<class T, unsigned long N>
constexpr unsigned long count([T; N]) { return N; }
static_assert(count([char; 7]{}) == 7);

template<class T>
constexpr auto first(T a) { return a[0]; }
static_assert(first([int; 2]{5, 6}) == 5);

template<unsigned long N>
using Bytes = [unsigned char; N];
static_assert(sizeof(Bytes<16>) == 16);

// A '[' after something that can end a type is not an array type, and
// lambdas and attributes are unaffected.
int builtin[3];
[[nodiscard]] int attr();
auto lam = [](int x) { return x; };
int subscript() { return builtin[0] + lam(1); }

// '[[' starts an attribute unless its outer brackets hold a ';', so a nested
// array type can begin a statement or a parameter, and an array type can
// follow an attribute.
int nested([[char; 2]; 3] p) {
  [[int; 2]; 2] grid {1, 2, 3, 4};
  [[maybe_unused]] [int; 1] one = {1};
  return grid[1][1] + p[0][0];
}

#ifndef PRINT
struct Incomplete; // expected-note {{forward declaration of 'Incomplete'}}
void errors() {
  [int&; 2] refs; // expected-error {{'type name' declared as array of references of type 'int &'}} \
                  // expected-note {{in instantiation of template class '[int &; 2]' requested here}}
  [Incomplete; 2] inc; // expected-error {{field has incomplete type 'Incomplete[2]'}} \
                       // expected-note {{in instantiation of template class '[Incomplete; 2]' requested here}}
  [int; -1] neg; // expected-error {{non-type template argument evaluates to -1, which cannot be narrowed to type '__size_t' (aka 'unsigned long')}} \
                 // expected-error {{array is too large}} \
                 // expected-note {{in instantiation of template class '[int; 18446744073709551615]' requested here}}
}
#endif

// CHECK: static_assert(sizeof([int; 3]) == 12);
// CHECK: static_assert(sizeof({{\[\[}}char; 2]; 3]) == 6);
// CHECK: constexpr int sum([int; 3] a) {
// CHECK: return a[0] + a[1] + a[2];
// CHECK: mut c[1] = 10;
