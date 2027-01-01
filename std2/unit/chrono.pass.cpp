// std2::chrono: duration (the unit functions, count and the conversions,
// arithmetic at the limits, comparisons, negative spans), time_point
// arithmetic and comparisons, steady_clock and system_clock, and
// this_thread::sleep_for and yield.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cstdint>

#include "Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;

const std::int64_t max64 = 0x7fffffffffffffffLL;
const std::int64_t min64 = -max64 - 1;

constexpr void units() safe {
  CHECK_EQ(chrono::duration().count(), 0);
  CHECK_EQ(chrono::duration(17).count(), 17);
  CHECK_EQ(chrono::nanoseconds(5).count(), 5);
  CHECK_EQ(chrono::microseconds(5).count(), 5000);
  CHECK_EQ(chrono::milliseconds(5).count(), 5000000);
  CHECK_EQ(chrono::seconds(5).count(), 5000000000LL);
  CHECK_EQ(chrono::minutes(2).count(), 120000000000LL);
  CHECK_EQ(chrono::hours(1).count(), 3600000000000LL);
  CHECK_EQ(chrono::seconds(-1).count(), -1000000000LL);
  CHECK_EQ(chrono::hours(0).count(), 0);
}

// Conversions round toward zero, for negative spans too.
constexpr void conversions() safe {
  chrono::duration d = chrono::nanoseconds(2500000999LL);
  CHECK_EQ(d.to_microseconds(), 2500000);
  CHECK_EQ(d.to_milliseconds(), 2500);
  CHECK_EQ(d.to_seconds(), 2);
  CHECK(d.to_seconds_double() > 2.5 && d.to_seconds_double() < 2.50001);
  chrono::duration n = chrono::nanoseconds(-2500000999LL);
  CHECK_EQ(n.to_microseconds(), -2500000);
  CHECK_EQ(n.to_milliseconds(), -2500);
  CHECK_EQ(n.to_seconds(), -2);
  CHECK(n.to_seconds_double() < -2.5);
  CHECK_EQ(chrono::nanoseconds(999).to_microseconds(), 0);
  CHECK_EQ(chrono::milliseconds(500).to_seconds_double(), 0.5);
}

constexpr void arithmetic() safe {
  chrono::duration a = chrono::seconds(3);
  chrono::duration b = chrono::milliseconds(500);
  CHECK_EQ((a + b).to_milliseconds(), 3500);
  CHECK_EQ((a - b).to_milliseconds(), 2500);
  CHECK_EQ((b - a).to_milliseconds(), -2500);
  CHECK_EQ((b * 4).to_seconds(), 2);
  CHECK_EQ((b * -4).to_seconds(), -2);
  CHECK_EQ((b * 0).count(), 0);
  CHECK_EQ((a / 2).to_milliseconds(), 1500);
  CHECK_EQ((a / -2).to_milliseconds(), -1500);
  CHECK_EQ((chrono::nanoseconds(7) / 2).count(), 3);
  CHECK_EQ((chrono::nanoseconds(-7) / 2).count(), -3);
  CHECK_EQ((a / -1).to_seconds(), -3);
}

// The whole 64-bit range is usable; only leaving it panics (chrono.panic.cpp).
constexpr void limits() safe {
  chrono::duration most = chrono::nanoseconds(max64);
  chrono::duration least = chrono::nanoseconds(min64);
  CHECK_EQ((most + chrono::duration()).count(), max64);
  CHECK_EQ((most - chrono::nanoseconds(1) + chrono::nanoseconds(1)).count(), max64);
  CHECK_EQ((least + chrono::nanoseconds(1) - chrono::nanoseconds(1)).count(), min64);
  CHECK_EQ((most + least).count(), -1);
  CHECK_EQ((most * 1).count(), max64);
  CHECK_EQ((most * -1).count(), min64 + 1);
  CHECK_EQ((most / -1).count(), min64 + 1);
  CHECK_EQ((least / 1).count(), min64);
  CHECK_EQ((least / 2).count(), min64 / 2);
  CHECK_EQ((most / max64).count(), 1);
  CHECK(most.to_seconds() > 9000000000LL);
}

constexpr void comparisons() safe {
  chrono::duration a = chrono::seconds(1);
  chrono::duration b = chrono::milliseconds(1000);
  chrono::duration c = chrono::seconds(2);
  chrono::duration n = chrono::seconds(-1);
  CHECK(a == b);
  CHECK(!(a == c));
  CHECK(a != c);
  CHECK(!(a != b));
  CHECK(a < c);
  CHECK(!(c < a));
  CHECK(!(a < b));
  CHECK(a <= b);
  CHECK(a <= c);
  CHECK(!(c <= a));
  CHECK(c > a);
  CHECK(!(a > c));
  CHECK(!(a > b));
  CHECK(a >= b);
  CHECK(c >= a);
  CHECK(!(a >= c));
  CHECK(n < chrono::duration());
  CHECK(n < a);
}

struct test_clock { };

void time_points() safe {
  using point = chrono::time_point<test_clock>;
  point epoch{};
  CHECK_EQ(epoch.time_since_epoch().count(), 0);
  point one(chrono::seconds(1));
  point three = one + chrono::seconds(2);
  CHECK_EQ(three.time_since_epoch().to_seconds(), 3);
  CHECK_EQ((three - one).to_seconds(), 2);
  CHECK_EQ((one - three).to_seconds(), -2);
  CHECK_EQ((three - chrono::seconds(3)).time_since_epoch().count(), 0);
  CHECK_EQ((one - chrono::seconds(2)).time_since_epoch().to_seconds(), -1);

  CHECK(one == point(chrono::milliseconds(1000)));
  CHECK(!(one == three));
  CHECK(one != three);
  CHECK(one < three);
  CHECK(!(three < one));
  CHECK(one <= three);
  CHECK(one <= one);
  CHECK(!(three <= one));
  CHECK(three > one);
  CHECK(!(one > three));
  CHECK(three >= one);
  CHECK(one >= one);
  CHECK(!(one >= three));
}

// The steady clock never goes backwards.
void steady() safe {
  auto last = chrono::steady_clock::now();
  for (int i = 0; i < 1000; ++i) {
    auto now = chrono::steady_clock::now();
    CHECK(now >= last);
    CHECK((now - last) >= chrono::duration());
    last = now;
  }
}

// The wall clock counts from 1970 and reads after 2020-01-01.
void system() safe {
  auto now = chrono::system_clock::now();
  CHECK(now.time_since_epoch() > chrono::seconds(1577836800));
  CHECK(now > chrono::time_point<chrono::system_clock>());
}

// A sleep lasts at least as long as asked; zero and negative return at once.
void sleeping() safe {
  auto start = chrono::steady_clock::now();
  std2::this_thread::sleep_for(chrono::milliseconds(5));
  auto mid = chrono::steady_clock::now();
  CHECK((mid - start) >= chrono::milliseconds(5));
  std2::this_thread::sleep_for(chrono::duration());
  std2::this_thread::sleep_for(chrono::hours(-1));
  std2::this_thread::sleep_for(chrono::nanoseconds(min64));
  std2::this_thread::yield();
  auto stop = chrono::steady_clock::now();
  // Generous: the three calls above must not have slept for an hour.
  CHECK((stop - mid) < chrono::seconds(30));
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(units);
ALSO_CONSTANT(conversions);
ALSO_CONSTANT(arithmetic);
ALSO_CONSTANT(limits);
ALSO_CONSTANT(comparisons);

int main() safe {
  units();
  conversions();
  arithmetic();
  limits();
  comparisons();
  time_points();
  steady();
  system();
  sleeping();
  return 0;
}
