// Translated from rust-lang/rust library/std/tests/time.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 7 of the file's 15 tests are translated, 6 here and
// instant_monotonic_concurrent in std_time-threads.pass.cpp. Instant is
// time_point<steady_clock>, SystemTime is time_point<system_clock>,
// UNIX_EPOCH is its default value, duration_since is `-`, and elapsed is
// `now() - a`. instant_math is translated up to its checked_add and
// checked_sub lines, which std2 has no counterpart for. Not translated:
//   - std2 has no such function: checked_* and saturating_* on time points
//     (instant_checked_duration_since_nopanic,
//     instant_saturating_duration_since_nopanic, system_time_saturating),
//     MAX / MIN time points (system_time_max_min,
//     system_time_duration_since_max_range_on_unix), a Result from
//     duration_since (system_time_math), big_math.
//   - deliberate difference, durations are signed in std2:
//     instant_duration_since_saturates expects an earlier-minus-later
//     difference to be zero, and std2 gives the negative span.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;
using Instant = chrono::time_point<chrono::steady_clock>;
using SystemTime = chrono::time_point<chrono::system_clock>;

// The original's assert_almost_eq!: equal to within a microsecond.
void assert_almost_eq(Instant a, Instant b) safe {
  if (a != b) {
    Instant hi = a > b ? a : b;
    Instant lo = a > b ? b : a;
    CHECK(hi - chrono::microseconds(1) <= lo);
  }
}

void instant_monotonic() safe {
  Instant a = chrono::steady_clock::now();
  for (;;) {
    Instant b = chrono::steady_clock::now();
    CHECK(b >= a);
    if (b > a) break;
  }
}

void instant_elapsed() safe {
  Instant a = chrono::steady_clock::now();
  chrono::duration elapsed = chrono::steady_clock::now() - a;
  (void)elapsed;
}

void instant_math() safe {
  Instant a = chrono::steady_clock::now();
  Instant b = chrono::steady_clock::now();
  chrono::duration dur = b - a;
  assert_almost_eq(b - dur, a);
  assert_almost_eq(a + dur, b);

  chrono::duration second = chrono::seconds(1);
  assert_almost_eq(a - second + second, a);
}

void instant_math_is_associative() safe {
  Instant now = chrono::steady_clock::now();
  chrono::duration offset = chrono::milliseconds(5);
  // Changing the order of instant math shouldn't change the results,
  // especially when the expression reduces to X + identity.
  CHECK_EQ((now + offset) - now, (now - now) + offset);

  // On any platform, `Instant` should have the same resolution as `Duration`
  // (e.g. 1 nanosecond) or better. Otherwise, math will be non-associative.
  Instant now2 = chrono::steady_clock::now();
  chrono::duration provided_offset = chrono::nanoseconds(1);
  Instant later = now2 + provided_offset;
  chrono::duration measured_offset = later - now2;
  CHECK_EQ(measured_offset, provided_offset);
}

void system_time_elapsed() safe {
  SystemTime a = chrono::system_clock::now();
  chrono::duration elapsed = chrono::system_clock::now() - a;
  (void)elapsed;
}

void since_epoch() safe {
  SystemTime UNIX_EPOCH{};
  SystemTime ts = chrono::system_clock::now();
  chrono::duration a = ts - (UNIX_EPOCH + chrono::seconds(1));
  chrono::duration b = ts - UNIX_EPOCH;
  CHECK(b > a);
  CHECK_EQ(b - a, chrono::seconds(1));

  chrono::duration thirty_years = chrono::seconds(1) * 60 * 60 * 24 * 365 * 30;
  // let's assume that we're all running computers later than 2000.
  CHECK(a > thirty_years);

  // let's assume that we're all running computers earlier than 2090.
  // Should give us ~70 years to fix this!
  chrono::duration hundred_twenty_years = thirty_years * 4;
  CHECK(a < hundred_twenty_years);
}

int main() safe {
  instant_monotonic();
  instant_elapsed();
  instant_math();
  instant_math_is_associative();
  system_time_elapsed();
  since_epoch();
  return 0;
}
