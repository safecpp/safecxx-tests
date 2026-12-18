// The lifetime parameterization is part of a function type: functions with
// different lifetime arguments or outlives-constraints have different types,
// while the names of lifetime parameters don't matter. Lifetime arguments
// themselves are sugar and don't change the types of objects. The
// parameterization is mangled as a vendor-extended qualifier.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - %s | FileCheck %s --check-prefix=CODEGEN

#feature on safety

using F1 = void/(a, b)(int^/a, int^/b);
using F1Renamed = void/(x, y)(int^/x, int^/y);
using F2 = void/(a, b where a : b)(int^/a, int^/b);
using F5 = void/(a)(int^/a, int^/a);
using FStatic = void(int^/static);
using Unbound = void(int^, int^);

static_assert(__is_same(F1, F1Renamed));
static_assert(!__is_same(F1, F2));
static_assert(!__is_same(F1, F5));
// Lifetime elision gives each unbound parameter lifetime its own parameter.
static_assert(__is_same(F1, Unbound));
static_assert(!__is_same(FStatic, void(int^)));

// Lifetime arguments on an object's type are sugar.
static_assert(__is_same(int^/static, int^));
int g = 0;
const int^/static gs = ^const g;
static_assert(__is_same(decltype(gs), const int^));

// A function's type keeps its lifetime parameterization.
auto first/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a {
  return x;
}
static_assert(__is_same(decltype(first),
                        auto/(p, q)(const int^/p, const int^/q) safe
                            -> const int^/p));
static_assert(!__is_same(decltype(first),
                         auto/(p, q)(const int^/p, const int^/q) safe
                             -> const int^/q));

// Converting between function pointers with different parameterizations is
// an error.
void (*pf1)/(a, b)(int^/a, int^/b) = nullptr;
#ifdef ERRORS
void (*pf5)/(a)(int^/a, int^/a) = pf1; // expected-error {{cannot initialize a variable of type}}
#endif

// CODEGEN-DAG: define {{.*}}@_Z5take1PU12lt2_f0x0f0x1FvU6borrowiS_E(
void take1(F1 *) {}
// CODEGEN-DAG: define {{.*}}@_Z5take2PU16lt2c0o1_f0x0f0x1FvU6borrowiS_E(
void take2(F2 *) {}
// CODEGEN-DAG: define {{.*}}@_Z5take5PU12lt1_f0x0f0x0FvU6borrowiS_E(
void take5(F5 *) {}
// CODEGEN-DAG: define {{.*}}@_Z6takeStPU5lt0_sFvU6borrowiE(
void takeSt(FStatic *) {}
// The name of a function is mangled from its parameter types alone.
// CODEGEN-DAG: define {{.*}}@_Z5firstU6borrowKiS0_(
