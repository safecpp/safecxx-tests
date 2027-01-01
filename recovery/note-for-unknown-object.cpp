// A file with many errors, where the compiler stopped with an internal error
// while it described a call for a note: the object of the call had no known
// type. The errors themselves are not the subject: the macro CHECK_EQ is
// given arguments with commas in them, which is the mistake this file was
// first written with.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only -ferror-limit=20 -I %S/../std2/unit %s 2>&1 | FileCheck %s
// CHECK: error: too many arguments provided to function-like macro invocation
// CHECK: fatal error: too many errors emitted

#include "Inputs/check.h"

#feature on safety

using std2::cloneable;
using std2::default_value;
using std2::equal;
using std2::hashable;
using std2::ordered;
using std2::ordering;

enum class colour { red, green, blue };

// cmp and the four comparisons that come from it.
template<class T>
constexpr void orders(const T^ low, const T^ high) safe {
  CHECK(impl<T, ordered>::cmp(low, high) == ordering::less);
  CHECK(impl<T, ordered>::cmp(high, low) == ordering::greater);
  CHECK(impl<T, ordered>::cmp(low, low) == ordering::equal);
  CHECK(impl<T, ordered>::lt(low, high));
  CHECK(!impl<T, ordered>::lt(low, low));
  CHECK(impl<T, ordered>::le(low, low));
  CHECK(!impl<T, ordered>::le(high, low));
  CHECK(impl<T, ordered>::gt(high, low));
  CHECK(!impl<T, ordered>::gt(low, low));
  CHECK(impl<T, ordered>::ge(low, low));
  CHECK(!impl<T, ordered>::ge(low, high));
}

// eq and ne, and that equal values hash alike.
template<class T>
constexpr void equals(const T^ a, const T^ same, const T^ other) safe {
  CHECK(impl<T, equal>::eq(a, same));
  CHECK(!impl<T, equal>::ne(a, same));
  CHECK(!impl<T, equal>::eq(a, other));
  CHECK(impl<T, equal>::ne(a, other));
}

template<class T>
constexpr void hashes(const T^ a, const T^ same, const T^ other) safe {
  CHECK_EQ(impl<T, hashable>::hash(a), impl<T, hashable>::hash(same));
  CHECK(impl<T, hashable>::hash(a) != impl<T, hashable>::hash(other));
}

constexpr void numbers() safe {
  int a = 3, same = 3, other = 7;
  equals(^const a, ^const same, ^const other);
  hashes(^const a, ^const same, ^const other);
  orders(^const a, ^const other);
  CHECK_EQ(impl<int, cloneable>::clone(a), 3);
  CHECK_EQ(impl<int, default_value>::make(), 0);
  long long wide = -5, wider = 1LL << 40;
  orders(^const wide, ^const wider);
  unsigned char small = 1, big = 200;
  orders(^const small, ^const big);
  double x = 1.5, y = 1.5, z = 2.5;
  equals(^const x, ^const y, ^const z);
  CHECK_EQ(impl<double, cloneable>::clone(x), 1.5);
  CHECK_EQ(impl<double, default_value>::make(), 0.0);
}

constexpr void other_scalars() safe {
  bool no = false, also_no = false, yes = true;
  equals(^const no, ^const also_no, ^const yes);
  orders(^const no, ^const yes);
  CHECK(!impl<bool, default_value>::make());
  char c = 'a', same = 'a', d = 'b';
  equals(^const c, ^const same, ^const d);
  hashes(^const c, ^const same, ^const d);
  orders(^const c, ^const d);
  colour r = colour::red, also_r = colour::red, b = colour::blue;
  equals(^const r, ^const also_r, ^const b);
  hashes(^const r, ^const also_r, ^const b);
  orders(^const r, ^const b);
  CHECK(impl<colour, cloneable>::clone(b) == colour::blue);
}

constexpr void arrays() safe {
  [int; 3] a{1, 2, 3}, same{1, 2, 3}, other{1, 2, 4};
  equals(^const a, ^const same, ^const other);
  hashes(^const a, ^const same, ^const other);
  orders(^const a, ^const other);
  [int; 3] copy = impl<[int; 3], cloneable>::clone(a);
  CHECK(impl<[int; 3], equal>::eq(copy, a));
  // An array of arrays compares element by element too.
  [[int; 2]; 2] m{[int; 2]{1, 2}, [int; 2]{3, 4}}, n{[int; 2]{1, 2}, [int; 2]{3, 5}};
  orders(^const m, ^const n);
}

constexpr void slices() safe {
  [int; 3] a{1, 2, 3}, b{1, 2, 3}, c{1, 2, 4};
  [int; 2] shorter{1, 2};
  const [int; dyn]^ sa = ^const a;
  const [int; dyn]^ sb = ^const b;
  const [int; dyn]^ sc = ^const c;
  const [int; dyn]^ ss = ^const shorter;
  CHECK(impl<[int; dyn], equal>::eq(sa, sb));
  CHECK(impl<[int; dyn], equal>::ne(sa, sc));
  CHECK(!impl<[int; dyn], equal>::eq(sa, ss));
  CHECK(impl<[int; dyn], ordered>::cmp(sa, sc) == ordering::less);
  // A slice orders after the shorter one it begins with.
  CHECK(impl<[int; dyn], ordered>::cmp(sa, ss) == ordering::greater);
  CHECK(impl<[int; dyn], ordered>::cmp(sa, sb) == ordering::equal);
  CHECK_EQ(impl<[int; dyn], hashable>::hash(sa), impl<[int; dyn], hashable>::hash(sb));
  CHECK(impl<[int; dyn], hashable>::hash(sa) != impl<[int; dyn], hashable>::hash(sc));
}

constexpr void tuples() safe {
  using T = (int, char);
  T a = (1, 'x'), same = (1, 'x'), other = (1, 'y'), later = (2, 'a');
  equals(^const a, ^const same, ^const other);
  hashes(^const a, ^const same, ^const other);
  orders(^const a, ^const other);
  // The first element decides before the second is looked at.
  orders(^const other, ^const later);
  T copy = impl<T, cloneable>::clone(a);
  CHECK(copy == a);
  CHECK(a == same);
  CHECK(!(a == other));
  CHECK(a < other);
  CHECK(other > a);
  CHECK(a <= same);
  CHECK(a >= same);
  CHECK(!(later <= a));
  // One element, and none.
  (int,) one = (4,), more = (5,);
  orders(^const one, ^const more);
  () unit{}, also_unit{};
  CHECK(impl<(), equal>::eq(unit, also_unit));
  CHECK(impl<(), ordered>::cmp(unit, also_unit) == ordering::equal);
  // Nested.
  using N = ((int, int), int);
  N p = ((1, 2), 3), q = ((1, 3), 0);
  orders(^const p, ^const q);
}

constexpr void class_tuples() safe {
  using T = std2::tuple<int, char>;
  T a{1, 'x'}, same{1, 'x'}, other{1, 'y'};
  equals(^const a, ^const same, ^const other);
  hashes(^const a, ^const same, ^const other);
  orders(^const a, ^const other);
  T copy = impl<T, cloneable>::clone(a);
  CHECK(impl<T, equal>::eq(copy, a));
}

constexpr void pairs() safe {
  using P = std2::pair<int, char>;
  P a(1, 'x'), same(1, 'x'), other(1, 'y'), later(2, 'a');
  equals(^const a, ^const same, ^const other);
  hashes(^const a, ^const same, ^const other);
  orders(^const a, ^const other);
  orders(^const other, ^const later);
  P copy = impl<P, cloneable>::clone(a);
  CHECK(impl<P, equal>::eq(copy, a));
  P zero = impl<P, default_value>::make();
  CHECK_EQ(zero.first, 0);
  CHECK_EQ(zero.second, '\0');
}

constexpr void optionals() safe {
  using O = std2::optional<int>;
  O a = .some(3), same = .some(3), other = .some(4), none = .none, also_none = .none;
  equals(^const a, ^const same, ^const other);
  hashes(^const a, ^const same, ^const other);
  orders(^const a, ^const other);
  // none comes before every value, and equals only itself.
  orders(^const none, ^const a);
  equals(^const none, ^const also_none, ^const a);
  O made = impl<O, default_value>::make();
  CHECK(made.is_none());
  O copy = impl<O, cloneable>::clone(a);
  CHECK(impl<O, equal>::eq(copy, a));
}

constexpr void conversions() safe {
  // A value into an optional of it, and a number into a wider one.
  std2::optional<int> o = std2::into<std2::optional<int>>(5);
  CHECK_EQ(o.unwrap_or(0), 5);
  long long wide = std2::into<long long>(7);
  CHECK_EQ(wide, 7);
  double d = std2::into<double>(3);
  CHECK_EQ(d, 3.0);
}

constexpr void pointers() safe {
  int x = 1;
  int* p = &x;
  int* q = impl<int*, cloneable>::clone(p);
  CHECK(p == q);
  const int^ b = ^const x;
  const int^ c = impl<const int^, cloneable>::clone(b);
  CHECK_EQ(*c, 1);
}

ALSO_CONSTANT(numbers);
ALSO_CONSTANT(other_scalars);
ALSO_CONSTANT(arrays);
ALSO_CONSTANT(slices);
ALSO_CONSTANT(tuples);
ALSO_CONSTANT(class_tuples);
ALSO_CONSTANT(pairs);
ALSO_CONSTANT(optionals);
ALSO_CONSTANT(conversions);
ALSO_CONSTANT(pointers);

int main() safe {
  numbers();
  other_scalars();
  arrays();
  slices();
  tuples();
  class_tuples();
  pairs();
  optionals();
  conversions();
  pointers();
  return 0;
}
