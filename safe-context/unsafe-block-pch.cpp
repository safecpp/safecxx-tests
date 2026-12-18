// An unsafe-block survives a PCH round trip.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch -o %t.pch %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -include-pch -Xclang %t.pch -Xclang -verify %s

#feature on safety

#ifndef HEADER
#define HEADER

constexpr int from_header() {
  unsafe { int x = 7; }
  return x;
}

template <typename T> constexpr T from_header_template(T v) {
  unsafe { T y = v * 2; }
  return y;
}

#else

// expected-no-diagnostics
static_assert(from_header() == 7);
static_assert(from_header_template(4) == 8);

#endif
