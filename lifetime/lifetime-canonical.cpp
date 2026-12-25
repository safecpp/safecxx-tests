// Lifetime canonicalization: the outlives-constraints of a function type form
// a graph whose strongly connected components are the canonical lifetime
// parameters, so equivalent parameterizations are the same type. Examples
// from the draft's "Lifetime canonicalization" section, and the corner cases
// of the canonical form: 'static', transitive and unused lifetimes.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - %s | FileCheck %s --check-prefix=CODEGEN

#feature on safety

// The draft's examples.
using F1 = void/(a, b)(int^/a, int^/b) safe;
using F2 = void/(a, b where a : b)(int^/a, int^/b) safe;
using F3 = void/(a, b where b : a)(int^/b, int^/a) safe;
static_assert(__is_same(F2, F3));
static_assert(!__is_same(F1, F2));

using F4 = void/(a, b where a : b, b : a)(int^/a, int^/b) safe;
using F5 = void/(a)                      (int^/a, int^/a) safe;
static_assert(__is_same(F4, F5));
static_assert(!__is_same(F2, F4));

// The direction of a constraint matters.
using F2Reversed = void/(a, b where b : a)(int^/a, int^/b) safe;
static_assert(!__is_same(F2, F2Reversed));

// A longer cycle collapses to one lifetime.
static_assert(__is_same(void/(a, b, c where a : b, b : c, c : a)
                            (int^/a, int^/b, int^/c),
                        void/(a)(int^/a, int^/a, int^/a)));

// A lifetime that outlives 'static' is 'static'.
static_assert(__is_same(void/(a where a : static)(int^/a),
                        void(int^/static)));
static_assert(__is_same(void/(a, b where a : b, b : static)(int^/a, int^/b),
                        void(int^/static, int^/static)));
static_assert(!__is_same(void/(a)(int^/a), void(int^/static)));

// Constraints implied by others don't change the type.
static_assert(__is_same(void/(a, b, c where a : b, b : c, a : c)
                            (int^/a, int^/b, int^/c),
                        void/(a, b, c where a : b, b : c)
                            (int^/a, int^/b, int^/c)));

// Unused lifetimes are dropped, but constraints through them are kept.
static_assert(__is_same(void/(a, b)(int^/a), void/(a)(int^/a))); // expected-warning {{lifetime parameter 'b' of the function isn't used}}
static_assert(__is_same(void/(a, b, c where a : b, b : c)(int^/a, int^/c),
                        void/(a, c where a : c)(int^/a, int^/c)));
static_assert(!__is_same(void/(a, b, c where a : b, b : c)(int^/a, int^/c),
                         void/(a, c)(int^/a, int^/c)));

// Lifetime parameters are numbered in order of first use.
static_assert(__is_same(void/(b, a where a : b)(int^/a, int^/b),
                        void/(x, y where x : y)(int^/x, int^/y)));

// An empty lifetime parameter list doesn't change the type.
static_assert(__is_same(void/()(int), void(int)));

// Redeclarations with equivalent parameterizations declare the same
// function.
void redecl/(a, b where a : b)(int^/a x, int^/b y);
void redecl/(y, x where y : x)(int^/y x, int^/x y);

#ifdef ERRORS
void redecl2/(a, b where a : b)(int^/a x, int^/b y);
void redecl2/(a, b where b : a)(int^/a x, int^/b y) { } // expected-error {{conflicting types for 'redecl2'}} expected-note@-1 {{previous declaration is here}}
#endif

// Equivalent parameterizations mangle the same.
// CODEGEN-DAG: define {{.*}}@_Z5take2PU4safeU16lt2c0o1_f0x0f0x1FvU6borrowiS_E(
void take2(F2 *) {}
// CODEGEN-DAG: define {{.*}}@_Z5take3PU4safeU16lt2c0o1_f0x0f0x1FvU6borrowiS_E(
void take3(F3 *) {}
// CODEGEN-DAG: define {{.*}}@_Z5take4PU4safeU12lt1_f0x0f0x0FvU6borrowiS_E(
void take4(F4 *) {}
