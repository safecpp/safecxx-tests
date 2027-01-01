// std2::split over shared and mutable slices, contains for slices,
// views::concat of three and four sources, and midpoint for floating point.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using std2::string;
using std2::vector;

// "12,3" for the slice {1, 2, 0, 3} split at zeros.
string pieces(const [int; dyn]^ s) safe {
  string out{};
  bool first = true;
  for (const [int; dyn]^ p : std2::split(s, [](const int^ x) safe { return *x == 0; })) {
    if (!first) mut out.push_back(',');
    first = false;
    for (int x : *p) mut out.append(std2::to_string(x).str());
  }
  return rel out;
}

void splitting() safe {
  CHECK(pieces(vector<int>{1, 2, 0, 3}.slice()) == "12,3");
  CHECK(pieces(vector<int>{}.slice()) == "");
  CHECK(pieces(vector<int>{4}.slice()) == "4");
  CHECK(pieces(vector<int>{0}.slice()) == ",");
  CHECK(pieces(vector<int>{0, 1, 0, 0, 2, 0}.slice()) == ",1,,2,");
  // An empty slice is one empty piece.
  vector<int> none{};
  auto it = std2::split(none.slice(), [](const int^) safe { return true; });
  CHECK((*(mut it.next()).or_panic())~length == 0);
  CHECK((mut it.next()).is_none());
  CHECK((mut it.next()).is_none());

  // The mutable pieces don't overlap, so they can be written together.
  vector<int> v{1, 0, 2, 3, 0, 4};
  int calls = 0;
  auto parts = std2::split(mut v.slice(), [n = ^calls](const int^ x) mutable safe {
    ++*n;
    return *x == 0;
  });
  [int; dyn]^ a = (mut parts.next()).or_panic();
  [int; dyn]^ b = (mut parts.next()).or_panic();
  a[0] = 10;
  b[1] = 30;
  a[0] += b[0];
  for ([int; dyn]^ rest : rel parts) rest[0] = 40;
  CHECK_EQ(calls, 6);
  CHECK(v == vector<int>{12, 0, 2, 30, 0, 40});
}

void searching() safe {
  vector<string> v{};
  mut v.push_back(string("a"));
  mut v.push_back(string("b"));
  string b("b"), c("c");
  CHECK(std2::contains(v.slice(), b));
  CHECK(!std2::contains(v.slice(), c));
  CHECK(!std2::contains(std2::subslice(v.slice(), 0, 0), b));
}

void joining() safe {
  vector<int> a{1, 2}, b{}, c{3}, d{4, 5};
  int n = 0;
  for (const int^ x : std2::views::concat(a.iter(), b.iter(), c.iter())) n = n * 10 + *x;
  CHECK_EQ(n, 123);
  n = 0;
  for (const int^ x : std2::views::concat(b.iter(), a.iter(), c.iter(), d.iter())) n = n * 10 + *x;
  CHECK_EQ(n, 12345);
  n = 0;
  for (const int^ x : std2::views::concat(b.iter(), b.iter())) n = 1;
  CHECK_EQ(n, 0);
}

constexpr void middle() safe {
  constexpr double max = std::numeric_limits<double>::max();
  constexpr double min = std::numeric_limits<double>::denorm_min();
  CHECK(std2::midpoint(1.0, 4.0) == 2.5);
  CHECK(std2::midpoint(-1.0f, 1.0f) == 0.0f);
  CHECK(std2::midpoint(max, max) == max);
  CHECK(std2::midpoint(max, -max) == 0);
  CHECK(std2::midpoint(min, min) == min);
  CHECK(std2::midpoint(max, min) == max / 2);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(middle);

int main() safe {
  splitting();
  searching();
  joining();
  middle();
}
