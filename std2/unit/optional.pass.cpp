// std2::optional: the alternatives, is_some / is_none, unwrap, expect,
// unwrap_or, ok_or, map, and_then, take, take_if, filter, or_else and ==,
// each on a value and on none, and that every value is dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

constexpr std2::optional<int> some(int v) safe { return .some(v); }
constexpr std2::optional<int> none() safe { return .none; }

// A callable that must not be called.
int never(int) safe { std2::panic("called for none"); }

constexpr void alternatives() safe {
  // A default-constructed optional is none.
  std2::optional<int> d{};
  CHECK(d.is_none());
  CHECK(!d.is_some());
  std2::optional<int> s = .some(5);
  CHECK(s.is_some());
  CHECK(!s.is_none());
  int seen = match(s) -> int { .some(x) => x; .none => -1; };
  CHECK_EQ(seen, 5);
  s = .none;
  CHECK(s.is_none());
}

constexpr void unwrap() safe {
  CHECK_EQ(some(3).or_panic(), 3);
  CHECK_EQ(some(4).expect("has a value"), 4);
}

constexpr void unwrap_or() safe {
  CHECK_EQ(some(3).unwrap_or(9), 3);
  CHECK_EQ(none().unwrap_or(9), 9);
}

constexpr void ok_or() safe {
  std2::expected<int, long> ok = some(3).ok_or(7L);
  CHECK(ok.is_ok());
  CHECK_EQ((rel ok).or_panic(), 3);
  std2::expected<int, long> err = none().ok_or(7L);
  CHECK(err.is_err());
  CHECK_EQ((rel err).err_or_panic(), 7L);
}

constexpr void map() safe {
  // The result type is what the callable returns.
  std2::optional<long> doubled = some(4).map([](int v) safe { return v * 2L; });
  CHECK_EQ((rel doubled).or_panic(), 8L);
  std2::optional<int> kept = none().map(never);
  CHECK(kept.is_none());
}

constexpr std2::optional<int> half(int v) safe {
  if (v % 2 != 0) return .none;
  return .some(v / 2);
}

constexpr void and_then() safe {
  CHECK_EQ(some(8).and_then(half).or_panic(), 4);
  CHECK(some(7).and_then(half).is_none());
  CHECK(none().and_then(half).is_none());
  CHECK_EQ(some(8).and_then(half).and_then(half).or_panic(), 2);
}

constexpr void take() safe {
  std2::optional<int> o = .some(6);
  std2::optional<int> taken = mut o.take();
  CHECK_EQ((rel taken).or_panic(), 6);
  CHECK(o.is_none());
  // Taking from none gives none and leaves none.
  CHECK(mut o.take().is_none());
  CHECK(o.is_none());
}

constexpr void take_if() safe {
  std2::optional<int> o = .some(6);
  // The predicate sees the value through a mutable borrow.
  std2::optional<int> kept = mut o.take_if([](int^ v) safe { return *v > 10; });
  CHECK(kept.is_none());
  CHECK(o.is_some());
  std2::optional<int> taken = mut o.take_if([](int^ v) safe { *v += 1; return *v > 6; });
  CHECK_EQ((rel taken).or_panic(), 7);
  CHECK(o.is_none());
  CHECK(mut o.take_if([](int^ v) safe { return true; }).is_none());
}

// The concept take_if is constrained by: the callable can be called in a
// safe context with a mutable borrow of the value.
constexpr void fn_mut_concept() safe {
  auto safe_test = [](int^ v) safe { return *v > 0; };
  auto plain_test = [](int^ v) { return *v > 0; };
  auto wrong_argument = [](std2::string^ v) safe { return true; };
  static_assert(std2::FnMut<decltype(safe_test), bool, int>);
  static_assert(!std2::FnMut<decltype(plain_test), bool, int>);
  static_assert(!std2::FnMut<decltype(wrong_argument), bool, int>);
}

constexpr void filter() safe {
  CHECK_EQ(some(4).filter([](int v) safe { return v % 2 == 0; }).or_panic(), 4);
  CHECK(some(5).filter([](int v) safe { return v % 2 == 0; }).is_none());
  CHECK(none().filter([](int v) safe { return true; }).is_none());
}

constexpr std2::optional<int> nine() safe { return .some(9); }
constexpr std2::optional<int> still_none() safe { return .none; }
std2::optional<int> not_called() safe { std2::panic("called for a value"); }

constexpr void or_else() safe {
  CHECK_EQ(some(1).or_else(not_called).or_panic(), 1);
  CHECK_EQ(none().or_else(nine).or_panic(), 9);
  CHECK(none().or_else(still_none).is_none());
}

constexpr void equality() safe {
  CHECK(some(1) == some(1));
  CHECK(!(some(1) == some(2)));
  CHECK(!(some(1) == none()));
  CHECK(!(none() == some(1)));
  CHECK(none() == none());
  CHECK(some(1) != some(2));
  CHECK(some(1) != none());
  CHECK(!(none() != none()));
}

// An optional of a borrow: the borrow is copied out, the object stays.
constexpr void borrows() safe {
  int x = 3;
  std2::optional<const int^> o = .some(^const x);
  const int^ r = (rel o).or_panic();
  CHECK_EQ(*r, 3);
  int y = 4;
  std2::optional<int^> m = .some(^y);
  *(rel m).or_panic() = 5;
  CHECK_EQ(y, 5);
}

std2::optional<counted> counted_some(int v) safe { return .some(counted(v)); }
std2::optional<counted> counted_none() safe { return .none; }
constexpr bool even(const counted^ c) safe { return c->value % 2 == 0; }

// Every member consumes or keeps its value without dropping it twice or
// leaking it.
void drops() safe {
  {
    std2::optional<counted> o = counted_some(1);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    counted c = counted_some(1).or_panic();
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(c.value, 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    counted c = counted_some(2).expect("value");
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // The fallback is dropped when it isn't used, and returned when it is.
    counted a = counted_some(1).unwrap_or(counted(9));
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(a.value, 1);
    counted b = counted_none().unwrap_or(counted(9));
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ(b.value, 9);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // The unused error of ok_or is dropped, and the unused value of none.
    std2::expected<counted, counted> ok = counted_some(1).ok_or(counted(7));
    CHECK_EQ(unit::live(), 1);
    std2::expected<counted, counted> err = counted_none().ok_or(counted(7));
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
  {
    std2::optional<int> v = counted_some(3).map([](counted c) safe { return c.value; });
    CHECK_EQ(unit::live(), 0);
    CHECK_EQ((rel v).or_panic(), 3);
    std2::optional<counted> w = counted_some(3).map([](counted c) safe { return counted(c.value + 1); });
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    std2::optional<counted> o = counted_some(4);
    std2::optional<counted> t = mut o.take();
    CHECK_EQ(unit::live(), 1);
    CHECK(o.is_none());
    std2::optional<counted> p = counted_some(5);
    std2::optional<counted> kept = mut p.take_if([](counted^ c) safe { return c->value > 9; });
    CHECK(kept.is_none());
    CHECK_EQ(unit::live(), 2);
    std2::optional<counted> gone = mut p.take_if([](counted^ c) safe { return c->value == 5; });
    CHECK(gone.is_some());
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // A value that filter rejects is dropped.
    std2::optional<counted> kept = counted_some(4).filter(even);
    CHECK_EQ(unit::live(), 1);
    std2::optional<counted> dropped = counted_some(5).filter(even);
    CHECK(dropped.is_none());
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    std2::optional<counted> a = counted_some(1).or_else(counted_none);
    std2::optional<counted> b = counted_none().or_else([]() safe { return counted_some(2); });
    CHECK_EQ(unit::live(), 2);
    CHECK(a == a);
    CHECK(a != b);
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // Assigning over a value drops the old one.
    std2::optional<counted> o = counted_some(1);
    o = counted_some(2);
    CHECK_EQ(unit::live(), 1);
    o = .none;
    CHECK_EQ(unit::live(), 0);
  }
  CHECK_EQ(unit::live(), 0);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(alternatives);
ALSO_CONSTANT(unwrap);
ALSO_CONSTANT(unwrap_or);
ALSO_CONSTANT(ok_or);
ALSO_CONSTANT(map);
ALSO_CONSTANT(and_then);
ALSO_CONSTANT(take);
ALSO_CONSTANT(take_if);
ALSO_CONSTANT(fn_mut_concept);
ALSO_CONSTANT(filter);
ALSO_CONSTANT(or_else);
ALSO_CONSTANT(equality);
ALSO_CONSTANT(borrows);

int main() safe {
  alternatives();
  unwrap();
  unwrap_or();
  ok_or();
  map();
  and_then();
  take();
  take_if();
  fn_mut_concept();
  filter();
  or_else();
  equality();
  borrows();
  drops();
  return 0;
}
