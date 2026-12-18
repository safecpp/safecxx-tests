// -fsafecxx-std-apinotes marks the standard library functions listed in the
// installed safecxx/std.apinotes as safe. Without it, calling them from a
// safe context is an error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -fsafecxx-std-apinotes -Xclang -verify=allow %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=deny %s

#include <bit>
#include <cmath>
#include <cstdlib>
#include <limits>

#feature on safety

double math(double d, float f) safe {
  double r = std::sqrt(d);  // deny-error {{which is not 'safe'}} deny-note {{wrap the statement in an 'unsafe' block}}
  r += std::sqrt(f);        // deny-error {{which is not 'safe'}} deny-note {{wrap the statement in an 'unsafe' block}}
  r += std::floor(d);       // deny-error {{which is not 'safe'}} deny-note {{wrap the statement in an 'unsafe' block}}
  r += ::fabs(d);           // deny-error {{which is not 'safe'}} deny-note {{wrap the statement in an 'unsafe' block}}
  r += std::isnan(d);       // deny-error {{which is not 'safe'}} deny-note {{wrap the statement in an 'unsafe' block}}
  return r;
}

int bits(unsigned u) safe {
  int r = std::popcount(u);               // deny-error {{which is not 'safe'}} deny-note {{wrap the statement in an 'unsafe' block}}
  r += std::numeric_limits<int>::max();   // deny-error {{which is not 'safe'}} deny-note {{wrap the statement in an 'unsafe' block}}
  return r;
}

// Not on the list: abs is undefined for INT_MIN, and abort is not listed.
int not_listed(int x) safe {
  int r = std::abs(x); // allow-error {{which is not 'safe'}} deny-error {{which is not 'safe'}} allow-note {{wrap the statement in an 'unsafe' block}} deny-note {{wrap the statement in an 'unsafe' block}}
  std::abort();        // allow-error {{which is not 'safe'}} deny-error {{which is not 'safe'}} allow-note {{wrap the statement in an 'unsafe' block}} deny-note {{wrap the statement in an 'unsafe' block}}
  return r;
}
