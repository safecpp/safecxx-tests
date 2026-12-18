// Translated from rust-lang/rust library/coretests/tests/time.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 8 of the file's 60 tests are translated. Duration::new(secs, nanos) is the
// helper `dur` below, from_secs and the others are std2::chrono's unit
// functions, and as_secs is to_seconds. In secs, the two lines that use
// from_nanos_u128 are left out. Not translated:
//   - std2::chrono::duration has no such function: from_days, from_weeks
//     (constructor_days, constructor_weeks and their overflow tests),
//     subsec_millis / subsec_micros / subsec_nanos (millis, micros, nanos),
//     abs_diff, checked_* and saturating_* (7 tests), division by a
//     duration and floating-point multiplication and division (14 tests),
//     summing an iterator (correct_sum), formatting (16 tests).
//   - const evaluation: duration_const.
//   - deliberate difference, one signed 64-bit count of nanoseconds where
//     Rust has unsigned seconds plus nanoseconds: sub_bad1 and sub_bad2
//     expect a negative result to panic, and std2 has negative durations;
//     new_overflow, from_mins_overflow, from_hours_overflow and
//     from_nanos_u128_overflow use values outside std2's range (std2's own
//     overflow panics are in unit/chrono.panic.cpp).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cstdint>

#include "../unit/Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;

// Rust's Duration::new(secs, nanos).
chrono::duration dur(std::int64_t secs, std::int64_t nanos) safe {
  return chrono::seconds(secs) + chrono::nanoseconds(nanos);
}

void creation() safe {
  CHECK(chrono::seconds(1) != chrono::seconds(0));
  CHECK_EQ(chrono::seconds(1) + chrono::seconds(2), chrono::seconds(3));
  CHECK_EQ(chrono::milliseconds(10) + chrono::seconds(4), dur(4, 10 * 1000000));
  CHECK_EQ(chrono::milliseconds(4000), dur(4, 0));
}

void constructor_hours() safe {
  CHECK_EQ(chrono::hours(1), chrono::seconds(3600));
  CHECK_EQ(chrono::hours(0), chrono::duration());
}

void constructor_minutes() safe {
  CHECK_EQ(chrono::minutes(1), chrono::seconds(60));
  CHECK_EQ(chrono::minutes(0), chrono::duration());
}

void secs() safe {
  CHECK_EQ(dur(0, 0).to_seconds(), 0);
  CHECK_EQ(dur(0, 500000005).to_seconds(), 0);
  CHECK_EQ(dur(0, 1050000001).to_seconds(), 1);
  CHECK_EQ(chrono::seconds(1).to_seconds(), 1);
  CHECK_EQ(chrono::milliseconds(999).to_seconds(), 0);
  CHECK_EQ(chrono::milliseconds(1001).to_seconds(), 1);
  CHECK_EQ(chrono::microseconds(999999).to_seconds(), 0);
  CHECK_EQ(chrono::microseconds(1000001).to_seconds(), 1);
  CHECK_EQ(chrono::nanoseconds(999999999).to_seconds(), 0);
  CHECK_EQ(chrono::nanoseconds(1000000001).to_seconds(), 1);
}

void add() safe {
  CHECK_EQ(dur(0, 0) + dur(0, 1), dur(0, 1));
  CHECK_EQ(dur(0, 500000000) + dur(0, 500000001), dur(1, 1));
}

void sub() safe {
  CHECK_EQ(dur(0, 1) - dur(0, 0), dur(0, 1));
  CHECK_EQ(dur(0, 500000001) - dur(0, 500000000), dur(0, 1));
  CHECK_EQ(dur(1, 0) - dur(0, 1), dur(0, 999999999));
}

void mul() safe {
  CHECK_EQ(dur(0, 1) * 2, dur(0, 2));
  CHECK_EQ(dur(1, 1) * 3, dur(3, 3));
  CHECK_EQ(dur(0, 500000001) * 4, dur(2, 4));
  CHECK_EQ(dur(0, 500000001) * 4000, dur(2000, 4000));
}

void div() safe {
  CHECK_EQ(dur(0, 1) / 2, dur(0, 0));
  CHECK_EQ(dur(1, 1) / 3, dur(0, 333333333));
  CHECK_EQ(dur(1, 1) / 7, dur(0, 142857143));
  CHECK_EQ(dur(99, 999999000) / 100, dur(0, 999999990));
}

int main() safe {
  creation();
  constructor_hours();
  constructor_minutes();
  secs();
  add();
  sub();
  mul();
  div();
  return 0;
}
