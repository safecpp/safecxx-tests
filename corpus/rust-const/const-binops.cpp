// Every binary operator in the initializer of a constant, on signed and
// unsigned integers, floating point and bool.
//
// Translated from rust-lang/rust tests/ui/consts/const-binops.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

constexpr bool near(double a, double b) safe { return (a > b ? a - b : b - a) < 1.0e-6; }

constexpr std::ptrdiff_t A = -4 + 3;
constexpr std::size_t A2 = 3 + 3;
constexpr double B = 3.0 + 2.7;
constexpr std::ptrdiff_t C = 3 - 4;
constexpr std::size_t D = 3 - 3;
constexpr double E = 3.0 - 2.7;
constexpr std::ptrdiff_t E2 = -3 * 3;
constexpr std::size_t F = 3 * 3;
constexpr double G = 3.3 * 3.3;
constexpr std::ptrdiff_t H = 3 / -1;
constexpr std::size_t I = 3 / 3;
constexpr double J = 3.3 / 3.3;
constexpr bool N = true && false;
constexpr bool O = true || false;
constexpr std::ptrdiff_t P = 3 & 1;
constexpr std::size_t Q = 1 & 3;
constexpr std::ptrdiff_t R = 3 | 1;
constexpr std::size_t S = 1 | 3;
constexpr std::ptrdiff_t T = 3 ^ 1;
constexpr std::size_t U = 1 ^ 3;
constexpr std::ptrdiff_t V = 1 << 3;
constexpr std::ptrdiff_t W = 1024 >> 4;
constexpr std::size_t X = 1024 >> 4;
constexpr bool Y = 1 == 1;
constexpr bool Z = 1.0 == 1.0;
constexpr bool AA = 1 <= 2;
constexpr bool AB = -1 <= 2;
constexpr bool AC = 1.0 <= 2.0;
constexpr bool AD = 1 < 2;
constexpr bool AE = -1 < 2;
constexpr bool AF = 1.0 < 2.0;
constexpr bool AG = 1 != 2;
constexpr bool AH = -1 != 2;
constexpr bool AI = 1.0 != 2.0;
constexpr bool AJ = 2 >= 1;
constexpr bool AK = 2 >= -2;
constexpr bool AL = 1.0 >= -2.0;
constexpr bool AM = 2 > 1;
constexpr bool AN = 2 > -2;
constexpr bool AO = 1.0 > -2.0;

static_assert(A == -1 && A2 == 6 && near(B, 5.7));
static_assert(C == -1 && D == 0 && near(E, 0.3));
static_assert(E2 == -9 && F == 9 && near(G, 10.89));
static_assert(H == -3 && I == 1 && near(J, 1.0));
static_assert(!N && O);
static_assert(P == 1 && Q == 1 && R == 3 && S == 3 && T == 2 && U == 2);
static_assert(V == 8 && W == 64 && X == 64);
static_assert(Y && Z && AA && AB && AC && AD && AE && AF && AG && AH && AI);
static_assert(AJ && AK && AL && AM && AN && AO);
