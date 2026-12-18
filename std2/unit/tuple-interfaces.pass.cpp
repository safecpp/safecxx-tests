// std2::tuple implements cloneable, equal, ordered and hashable when every
// member type does, so a tuple can be cloned, compared and used as a key.
// ref_cell: a copied shared guard counts as a borrow of its own; printing a
// panic message passes its length as an int.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

struct opaque { int v; };

void tuples() safe {
  using T = std2::tuple<int, std2::string>;
  static_assert(impl<T, std2::cloneable>);
  static_assert(impl<T, std2::equal>);
  static_assert(impl<T, std2::ordered>);
  static_assert(impl<T, std2::hashable>);
  static_assert(impl<std2::tuple<>, std2::equal>);
  // A member type without the impl leaves the tuple without it.
  static_assert(!impl<std2::tuple<int, opaque>, std2::equal>);
  static_assert(!impl<std2::tuple<opaque>, std2::hashable>);

  T a{1, std2::string("x")};
  T b = std2::clone(a);
  T c{1, std2::string("y")};
  T d{0, std2::string("z")};
  CHECK(impl<T, std2::equal>::eq(^const a, ^const b));
  CHECK(!impl<T, std2::equal>::eq(^const a, ^const c));
  CHECK(impl<T, std2::equal>::ne(^const a, ^const c));

  // The first members that differ decide the order.
  CHECK(std2::compare(a, c) == std2::ordering::less);
  CHECK(std2::compare(c, a) == std2::ordering::greater);
  CHECK(std2::compare(a, b) == std2::ordering::equal);
  CHECK(std2::compare(d, a) == std2::ordering::less);

  CHECK(impl<T, std2::hashable>::hash(^const a) == impl<T, std2::hashable>::hash(^const b));
  CHECK(impl<T, std2::hashable>::hash(^const a) != impl<T, std2::hashable>::hash(^const c));

  std2::unordered_map<T, int> m{};
  mut m.insert(std2::clone(a), 4);
  mut m.insert(std2::clone(c), 5);
  CHECK_EQ(m.size(), 2u);
  CHECK(m.get(b).is_some());
  CHECK(m.get(d).is_none());

  std2::tuple<> e{};
  CHECK(impl<std2::tuple<>, std2::equal>::eq(^const e, ^const e));
  CHECK(std2::compare(e, e) == std2::ordering::equal);

  // The members are copied, not shared: each tuple frees its own vector.
  using V = std2::tuple<std2::vector<int>, int>;
  std2::vector<int> items{};
  mut items.push_back(3);
  V p{rel items, 7};
  V q = std2::clone(p);
  CHECK(impl<V, std2::equal>::eq(^const p, ^const q));
}

void ref_cell_guards() safe {
  std2::ref_cell<int> c(5);
  {
    auto r = c.borrow();
    auto r2 = cpy r;
    CHECK(c.try_borrow_mut().is_none());
    drp r;
    CHECK(c.try_borrow_mut().is_none());
    CHECK_EQ(*r2, 5);
  }
  CHECK(c.try_borrow_mut().is_some());
}

int main() safe {
  tuples();
  ref_cell_guards();
  return 0;
}
