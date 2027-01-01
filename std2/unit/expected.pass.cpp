// std2::expected: the alternatives, is_ok / is_err, unwrap, expect,
// unwrap_or, unwrap_err, map, map_err, and_then and ==, each on a value and
// on an error, and that every value and error is dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;
using result = std2::expected<int, long>;

constexpr result ok(int v) safe { return .ok(v); }
constexpr result err(long e) safe { return .err(e); }

constexpr void alternatives() safe {
  result r = .ok(5);
  CHECK(r.is_ok());
  CHECK(!r.is_err());
  r = .err(7L);
  CHECK(r.is_err());
  CHECK(!r.is_ok());
  long seen = match(r) -> long { .ok(v) => v; .err(e) => -e; };
  CHECK_EQ(seen, -7L);
}

constexpr void unwrap() safe {
  CHECK_EQ(ok(3).or_panic(), 3);
  CHECK_EQ(ok(4).expect("has a value"), 4);
  CHECK_EQ(err(8).err_or_panic(), 8L);
}

constexpr void unwrap_or() safe {
  CHECK_EQ(ok(3).unwrap_or(9), 3);
  CHECK_EQ(err(8).unwrap_or(9), 9);
}

double never(int) safe { std2::panic("called for an error"); }
int never_err(long) safe { std2::panic("called for a value"); }

constexpr void map() safe {
  // The value type becomes what the callable returns; the error type stays.
  std2::expected<double, long> halved = ok(3).map([](int v) safe { return v / 2.0; });
  CHECK_EQ((rel halved).or_panic(), 1.5);
  std2::expected<double, long> kept = err(8).map(never);
  CHECK_EQ((rel kept).err_or_panic(), 8L);
}

constexpr void map_err() safe {
  std2::expected<int, int> narrowed = err(8).map_err([](long e) safe { return (int)e + 1; });
  CHECK_EQ((rel narrowed).err_or_panic(), 9);
  std2::expected<int, int> kept = ok(3).map_err(never_err);
  CHECK_EQ((rel kept).or_panic(), 3);
}

constexpr result half(int v) safe {
  if (v % 2 != 0) return .err(v);
  return .ok(v / 2);
}

constexpr void and_then() safe {
  CHECK_EQ(ok(8).and_then(half).or_panic(), 4);
  CHECK_EQ(ok(7).and_then(half).err_or_panic(), 7L);
  CHECK_EQ(err(1).and_then(half).err_or_panic(), 1L);
  // The first error ends the chain.
  CHECK_EQ(ok(6).and_then(half).and_then(half).err_or_panic(), 3L);
  // The value type may change along the chain.
  std2::expected<bool, long> big = ok(8).and_then([](int v) safe -> std2::expected<bool, long> {
    return .ok(v > 5);
  });
  CHECK((rel big).or_panic());
}

constexpr void equality() safe {
  CHECK(ok(1) == ok(1));
  CHECK(!(ok(1) == ok(2)));
  CHECK(err(1) == err(1));
  CHECK(!(err(1) == err(2)));
  // A value never equals an error, even when the payloads would compare equal.
  CHECK(!(ok(1) == err(1)));
  CHECK(!(err(1) == ok(1)));
  CHECK(ok(1) != ok(2));
  CHECK(ok(1) != err(1));
  CHECK(!(err(1) != err(1)));
}

using counted_result = std2::expected<counted, counted>;
counted_result counted_ok(int v) safe { return .ok(counted(v)); }
counted_result counted_err(int v) safe { return .err(counted(v)); }

void drops() safe {
  {
    counted_result a = counted_ok(1);
    counted_result b = counted_err(2);
    CHECK_EQ(unit::live(), 2);
    CHECK(a.is_ok());
    CHECK(b.is_err());
    CHECK(a == a);
    CHECK(a != b);
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
  {
    counted a = counted_ok(1).or_panic();
    counted b = counted_ok(2).expect("value");
    counted c = counted_err(3).err_or_panic();
    CHECK_EQ(unit::live(), 3);
    CHECK_EQ(a.value + b.value + c.value, 6);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // The fallback is dropped when it isn't used; the error is dropped when
    // it is.
    counted a = counted_ok(1).unwrap_or(counted(9));
    CHECK_EQ(unit::live(), 1);
    counted b = counted_err(2).unwrap_or(counted(9));
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ(a.value, 1);
    CHECK_EQ(b.value, 9);
  }
  CHECK_EQ(unit::live(), 0);
  {
    std2::expected<int, counted> a = counted_ok(4).map([](counted c) safe { return c.value; });
    CHECK_EQ(unit::live(), 0);
    std2::expected<int, counted> b = counted_err(5).map([](counted c) safe { return c.value; });
    CHECK_EQ(unit::live(), 1);
    std2::expected<counted, int> c = counted_err(6).map_err([](counted e) safe { return e.value; });
    CHECK_EQ(unit::live(), 1);
    std2::expected<counted, int> d = counted_ok(7).map_err([](counted e) safe { return e.value; });
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ((rel a).or_panic(), 4);
    CHECK_EQ((rel c).err_or_panic(), 6);
  }
  CHECK_EQ(unit::live(), 0);
  {
    counted_result a = counted_ok(1).and_then([](counted c) safe -> counted_result {
      return .ok(counted(c.value + 1));
    });
    CHECK_EQ(unit::live(), 1);
    counted_result b = counted_ok(1).and_then([](counted c) safe -> counted_result {
      return .err(rel c);
    });
    CHECK_EQ(unit::live(), 2);
    counted_result c = counted_err(3).and_then([](counted c) safe -> counted_result {
      return .ok(rel c);
    });
    CHECK_EQ(unit::live(), 3);
    CHECK(c.is_err());
  }
  CHECK_EQ(unit::live(), 0);
  {
    // Assigning over one alternative drops what it held.
    counted_result r = counted_ok(1);
    r = counted_err(2);
    CHECK_EQ(unit::live(), 1);
    r = counted_ok(3);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(alternatives);
ALSO_CONSTANT(unwrap);
ALSO_CONSTANT(unwrap_or);
ALSO_CONSTANT(map);
ALSO_CONSTANT(map_err);
ALSO_CONSTANT(and_then);
ALSO_CONSTANT(equality);

int main() safe {
  alternatives();
  unwrap();
  unwrap_or();
  map();
  map_err();
  and_then();
  equality();
  drops();
  return 0;
}
