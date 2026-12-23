// Safe code can call the functions of the C++ standard library that have no
// undefined behaviour for any argument, although they aren't declared 'safe':
// those that take and return numbers or std::byte, and those that end the
// program. Their types stay as the library declares them.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
// RUN: %safecxx -std=c++20 -xc++-header %S/Inputs/std-functions.h -o %t.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -include-pch %t.pch -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#include "Inputs/std-functions.h"

namespace user {
// Not the library's.
double sqrt(double x) { return x; }
struct numeric_limits { static int max() { return 0; } };
}

#feature on safety

double math(double d, float f, long double l, int i) safe {
  double r = std::sqrt(d) + std::sqrt(f) + std::sqrt(i) + ::sqrt(d) + ::sqrtf(f) + ::sqrtl(l);
  r += std::floor(d) + ::fabs(d) + std::abs(d) + std::pow(d, 2) + std::pow(d, f);
  r += std::sinh(d) + std::log1p(d) + std::expm1(d) + std::fma(d, d, d) + std::copysign(d, r);
  r += std::nextafter(d, r) + std::erf(d) + std::tgamma(d) + std::lerp(d, d, r) + std::ldexp(d, i);
  r += std::isnan(d) + std::isnormal(d) + std::signbit(f) + std::fpclassify(d) + std::lround(d);
  return r;
}

int integers(unsigned u, int i, std::byte b) safe {
  int r = std::popcount(u) + std::countl_zero(u) + std::rotl(u, i) + std::midpoint(i, 3);
  r += std::numeric_limits<int>::max() + std::numeric_limits<unsigned char>::lowest();
  r += std::cmp_less(i, u) + std::in_range<signed char>(i);
  std::byte c = (b | std::byte{1}) & ~(b ^ std::byte{2});
  return r + std::to_integer<int>(c);
}

void ends(int i) safe {
  assert(i > 0 && "positive");
  if (i == 1) std::abort();
  if (i == 2) ::abort();
  if (i == 3) std::_Exit(3);
  std::terminate();
}

// Undefined for some arguments, or taking pointers or references.
void rejected(int i, unsigned u, double d, std::byte b, const char* p) safe {
  (void)std::abs(i);            // expected-error {{calling 'abs', which is not 'safe', is unsafe in a safe context}}
  (void)::abs(i);               // expected-error {{calling 'abs', which is not 'safe', is unsafe in a safe context}}
  (void)std::bit_ceil(u);       // expected-error {{calling 'bit_ceil<unsigned int>', which is not 'safe', is unsafe in a safe context}}
  (void)std::max(i, i);         // expected-error {{which is not 'safe'}}
  (void)std::nan(p);            // expected-error {{calling 'nan', which is not 'safe', is unsafe in a safe context}}
  std::lgamma(d);         // expected-error {{calling 'lgamma', which is not 'safe', is unsafe in a safe context}}
  (void)(b << 1);         // expected-error {{which is not 'safe'}}
  std::exit(1);           // expected-error {{calling 'exit', which is not 'safe', is unsafe in a safe context}}
}

void complex(std::complex<double> z) safe {
  (void)std::sqrt(z);     // expected-error {{which is not 'safe'}}
}

// A name of the list declared elsewhere, or called with other pointers.
void imitations(double d, const char* p) safe {
  user::sqrt(d);                // expected-error {{calling 'sqrt', which is not 'safe', is unsafe in a safe context}}
  user::numeric_limits::max();  // expected-error {{calling 'max', which is not 'safe', is unsafe in a safe context}}
#ifdef __GLIBC__
  __assert_fail(p, p, 1, p);    // expected-error {{calling '__assert_fail', which is not 'safe', is unsafe in a safe context}}
#endif
}

// The library's function isn't given a 'safe' type.
static_assert(std::is_same_v<decltype(&::sqrtf), float (*)(float)> ||
              std::is_same_v<decltype(&::sqrtf), float (*)(float) noexcept>);
static_assert(std::is_same_v<decltype(std::popcount(1u)), int>);
