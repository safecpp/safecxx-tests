// The built-in tuples compare, order, hash and clone when their elements do,
// so they can be keys.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"
#include <limits>

#feature on safety

using std2::string;
struct opaque { int v; };

template<class T> concept comparable = requires(const T^ a) { *a == *a; };
template<class T> concept sortable = requires(const T^ a) { *a < *a; };

void operators() safe {
  (int, char) a {1, 'b'};
  (int, char) b {1, 'c'};
  CHECK(a == a);
  CHECK(a != b);
  CHECK(!(a == b));
  CHECK(a < b);
  CHECK(b > a);
  CHECK(a <= b);
  CHECK(!(a >= b));
  CHECK(a <= a);
  CHECK((1, 2) == (1, 2));
  CHECK((0, 9) < (1, 2));
  CHECK((string("x"), 1) == (string("x"), 1));
  CHECK((string("x"), 1) < (string("y"), 0));
  CHECK(((1, 2), 3) < ((1, 2), 4));
  CHECK((,) == (,));
  CHECK(!((,) < (,)));
  CHECK((1,) < (2,));

  static_assert(comparable<(int, string)>);
  static_assert(!comparable<(int, opaque)>);
  static_assert(!sortable<(int, opaque)>);
}

// A NaN is neither equal to nor ordered with anything, itself included.
constexpr void nan() safe {
  double n = std::numeric_limits<double>::quiet_NaN();
  (int, double) a {1, n};
  CHECK(!(a == a));
  CHECK(!(a < a));
  CHECK(!(a <= a));
  CHECK(!(a >= a));
  CHECK((0, n) < (1, n));
  static_assert(!impl<(int, double), std2::ordered>);
}

void interfaces() safe {
  using T = (int, string);
  static_assert(impl<T, std2::cloneable> && impl<T, std2::equal>);
  static_assert(impl<T, std2::ordered> && impl<T, std2::hashable>);
  static_assert(!impl<(int, opaque), std2::equal>);
  T a {1, string("a text that is too long to be stored in place")};
  T b = std2::clone(a);
  CHECK(a == b);
  CHECK(std2::compare(a, b) == std2::ordering::equal);
  CHECK_EQ(std2::hash<T>()(a), std2::hash<T>()(b));
  using I = (int, int);
  I p {1, 2}, q {2, 1};
  CHECK(std2::hash<I>()(p) != std2::hash<I>()(q));
}

void keys() safe {
  std2::map<(int, int), string> m{};
  mut m.insert((2, 1), string("c"));
  mut m.insert((1, 2), string("b"));
  mut m.insert((1, 1), string("a"));
  CHECK(m[(1, 2)] == string("b"));
  string all{};
  for (const string^ v : m.values()) mut all.append(v.str());
  CHECK(all == string("abc"));
  std2::unordered_map<(int, string), int> u{};
  mut u.insert((1, string("x")), 5);
  CHECK_EQ(u[(1, string("x"))], 5);
  CHECK(u.get((2, string("x"))).is_none());
  std2::vector<(int, int)> v { (3, 1), (1, 2), (1, 1) };
  std2::sort((mut v).slice());
  CHECK(v[0] == (1, 1) && v[1] == (1, 2) && v[2] == (3, 1));
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(nan);

int main() safe {
  operators();
  nan();
  interfaces();
  keys();
  return 0;
}
