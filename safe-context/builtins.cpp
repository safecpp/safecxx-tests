// Builtins on the allowlist may be called in a safe context: they have no
// undefined behaviour for any argument and do not use pointers. Others,
// such as __builtin_clz (undefined for zero), may not.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#include <utility>

#feature on safety

int allowed(int x, double d, unsigned u) safe {
  if (__builtin_expect(x > 0, 1))
    x = 1;
  int p = __builtin_popcount(u);
  double s = __builtin_sqrt(d) + __builtin_fabs(d);
  bool nan = __builtin_isnan(d);
  int moved = std::move(x);
  const int *addr = __builtin_addressof(x);
  (void)addr;
  return p + (int)s + nan + moved + __builtin_is_constant_evaluated();
}

int not_allowed(unsigned u) safe {
  int z = __builtin_clz(u); // expected-error {{calling '__builtin_clz', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  if (u == 7)
    __builtin_unreachable(); // expected-error {{calling '__builtin_unreachable', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  unsafe { z += __builtin_clz(u); }
  return z;
}
