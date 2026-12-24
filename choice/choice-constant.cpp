// A choice can be the value of a constant expression: the alternative and its
// payload are written into the program's data, for every kind of payload. A
// choice that keeps its alternative in the payload's own bytes (a niche)
// isn't a constant, except through an initializer that runs.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -O0 %s -lstdc++ -o %t && %t
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t && %t
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DERRORS %s

#include <cstdio>

#feature on safety
#include <std2.h>

struct point { int x; int y; };
choice shape {
  none,
  number(int),
  wide(double),
  at(point),
  text(const char*),
};

constinit const shape s0 = .none;
constinit const shape s1 = .number(7);
constinit const shape s2 = .wide(2.5);
constinit const shape s3 = shape::at(point{3, 4});
constinit const shape s4 = .text("literal");
constinit const std2::optional<int> some = .some(11);
constinit const std2::optional<int> none = .none;
constinit const [shape; 3] several { shape::number(1), shape::none(), shape::at(point{5, 6}) };
struct holder { int before; std2::optional<long> value; int after; };
constinit const holder held { 1, std2::optional<long>::some(2l), 3 };

int score(const shape^ s) safe {
  return match (*s) {
    .none => 1;
    .number(n) => n;
    .wide(d) => (int)(d * 10);
    .at(p) => p.x * 10 + p.y;
    .text(t) => t ? 100 : 0;
  };
}

#ifdef ERRORS
constexpr std2::optional<const int*> pointer = .none;
constexpr std2::optional<const int^/static> borrow = .none;
constinit const std2::optional<std2::box<int>> niche = .none; // expected-error {{variable does not have a constant initializer}}
#endif

int main() safe {
  int sum = score(^const s0) + score(^const s1) + score(^const s2) + score(^const s3) +
            score(^const s4);
  if (sum != 1 + 7 + 25 + 34 + 100) return 1;
  if (some.is_none() || (cpy some).or_panic() != 11 || none.is_some()) return 2;
  if (score(^const several[0]) + score(^const several[1]) + score(^const several[2]) != 58) return 3;
  if (held.before + held.after != 4 || held.value.is_none()) return 4;
  return 0;
}
