// The result of '<=>' can be tested in safe code, and a defaulted comparison
// is safe when what it does to each base and member is.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
// RUN: %safecxx -std=c++20 -DRUN %s -lstdc++ -o %t && %t

#include <compare>

struct legacy { int n; bool operator==(const legacy& o) const { return n == o.n; } };

#feature on safety

struct point { int x; int y; auto operator<=>(const point&) const = default; };
struct derived : point { double d; auto operator<=>(const derived&) const = default; };
struct only_equal { int n; friend bool operator==(const only_equal&, const only_equal&) = default; };
struct with_array { int n[3]; auto operator<=>(const with_array&) const = default; };
struct written {
  int n;
  std::strong_ordering operator<=>(self const^, const written^ o) safe { return self->n <=> o->n; }
  bool operator==(self const^, const written^ o) safe { return self->n == o->n; }
};
struct unsafe_member { legacy l; bool operator==(const unsafe_member&) const = default; };

int main() safe {
  point a{1, 2}, b{1, 3};
  if (!(a < b) || a > b || a == b || !(a != b) || !(a <= b) || a >= b) return 1;
  if ((a <=> b) >= 0 || !((a <=> b) < 0) || 0 < (a <=> b) || (a <=> a) != 0) return 2;
  if (std::is_gteq(a <=> b) || !std::is_eq(a <=> a)) return 3;
  if ((a <=> b) != std::strong_ordering::less) return 4;
  derived c{a, 1.5}, d{a, 2.5};
  if (!(c < d) || (c <=> d) != std::partial_ordering::less) return 5;
  only_equal e{1}, f{2};
  if (e == f) return 6;
  with_array g{{1, 2, 3}}, h{{1, 2, 4}};
  if (!(g < h)) return 7;
  written i{1}, j{2};
  if (!(i < j) || i == j) return 8;
  std::partial_ordering p = 1 <=> 2;
  if (!(p < 0)) return 9;
  if ((1.5 <=> 2.5) > 0) return 10;
  return 0;
}

#ifndef RUN
bool unsafe_ones(unsafe_member a, unsafe_member b) safe {
  return a == b; // expected-error {{calling 'operator==', which is not 'safe', is unsafe in a safe context}}
}
#endif
