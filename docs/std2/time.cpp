// The examples of spec/std2-guide/time.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: duration
void duration_construct() safe {
  chrono::duration zero;
  chrono::duration d(1500);  // nanoseconds
  assert(zero.count() == 0);
  assert(d == chrono::nanoseconds(1500));
}

// example: nanoseconds
void make_nanoseconds() safe {
  assert(chrono::nanoseconds(5).count() == 5);
}

// example: microseconds
void make_microseconds() safe {
  assert(chrono::microseconds(5) == chrono::nanoseconds(5000));
}

// example: milliseconds
void make_milliseconds() safe {
  chrono::duration timeout = chrono::milliseconds(250);
  assert(timeout == chrono::microseconds(250000));
}

// example: seconds
void make_seconds() safe {
  assert(chrono::seconds(2) == chrono::milliseconds(2000));
}

// example: minutes
void make_minutes() safe {
  assert(chrono::minutes(2) == chrono::seconds(120));
}

// example: hours
void make_hours() safe {
  assert(chrono::hours(24).to_seconds() == 86400);
}

// example: duration::count
void duration_count() safe {
  assert(chrono::microseconds(3).count() == 3000);
}

// example: duration::to_microseconds
void duration_to_microseconds() safe {
  assert(chrono::nanoseconds(2999).to_microseconds() == 2);
}

// example: duration::to_milliseconds
void duration_to_milliseconds() safe {
  assert(chrono::seconds(3).to_milliseconds() == 3000);
}

// example: duration::to_seconds
void duration_to_seconds() safe {
  assert(chrono::milliseconds(2500).to_seconds() == 2);
  assert(chrono::milliseconds(-2500).to_seconds() == -2);  // toward zero
}

// example: duration::to_seconds_double
void duration_to_seconds_double() safe {
  assert(chrono::milliseconds(2500).to_seconds_double() == 2.5);
}

// example: duration::operator+
void duration_plus() safe {
  chrono::duration d = chrono::minutes(1) + chrono::seconds(30);
  assert(d.to_seconds() == 90);
}

// example: duration::operator-
void duration_minus() safe {
  chrono::duration d = chrono::seconds(1) - chrono::seconds(3);
  assert(d == chrono::seconds(-2));  // a span can be negative
}

// example: duration::operator*
void duration_times() safe {
  chrono::duration delay = chrono::milliseconds(100);
  for (int i = 0; i < 3; ++i)
    delay = delay * 2;
  assert(delay == chrono::milliseconds(800));
}

// example: duration::operator/
void duration_divide() safe {
  assert(chrono::seconds(3) / 2 == chrono::milliseconds(1500));
  assert(chrono::nanoseconds(7) / 2 == chrono::nanoseconds(3));
}

// example: duration::checked_add
void duration_checked() safe {
  chrono::duration longest(INT64_MAX);
  assert(chrono::seconds(1).checked_add(chrono::seconds(2)).or_panic() == chrono::seconds(3));
  assert(longest.checked_add(chrono::nanoseconds(1)).is_none());
  assert(chrono::duration().checked_sub(longest).is_some());
  assert(longest.checked_mul(2).is_none());
  assert(chrono::seconds(3).checked_div(2).or_panic() == chrono::milliseconds(1500));
  assert(chrono::seconds(3).checked_div(0).is_none());
}

// example: duration::operator==
void duration_equal() safe {
  assert(chrono::seconds(1) == chrono::milliseconds(1000));
  assert(chrono::seconds(1) != chrono::seconds(2));
}

// example: duration::operator<
void duration_less() safe {
  assert(chrono::milliseconds(999) < chrono::seconds(1));
  assert(chrono::seconds(1) >= chrono::milliseconds(1000));
}

// example: duration display
void duration_display() safe {
  assert(format("{}", chrono::milliseconds(1500)) == "1.5s");
  assert(format("{}", chrono::milliseconds(20)) == "20ms");
  assert(format("{}", chrono::duration()) == "0ns");
}

// example: time_point
void time_point_construct() safe {
  using wall_time = chrono::time_point<chrono::system_clock>;
  wall_time epoch;  // 1970-01-01 00:00 UTC
  wall_time day_later(chrono::hours(24));
  assert(day_later - epoch == chrono::hours(24));
}

// example: time_point::time_since_epoch
void time_point_since_epoch() safe {
  chrono::time_point<chrono::system_clock> t(chrono::seconds(90));
  assert(t.time_since_epoch() == chrono::seconds(90));
}

// example: time_point::operator-
void time_point_minus() safe {
  auto start = chrono::steady_clock::now();
  auto end = start + chrono::seconds(5);
  assert(end - start == chrono::seconds(5));
  assert(start - end == chrono::seconds(-5));
  assert(end - chrono::seconds(5) == start);
}

// example: time_point::operator+
void time_point_plus() safe {
  auto now = chrono::steady_clock::now();
  auto deadline = now + chrono::seconds(30);
  assert(deadline > now);
}

// example: time_point::operator==
void time_point_equal() safe {
  auto t = chrono::steady_clock::now();
  assert(t == t + chrono::duration());
  assert(t != t + chrono::nanoseconds(1));
}

// example: time_point::operator<
void time_point_less() safe {
  auto earlier = chrono::steady_clock::now();
  auto later = earlier + chrono::milliseconds(1);
  assert(earlier < later);
  assert(later >= earlier);
}

// example: steady_clock::now
void steady_now() safe {
  auto start = chrono::steady_clock::now();
  long sum = 0;
  for (int i = 0; i < 1000; ++i)
    sum += i;
  chrono::duration took = chrono::steady_clock::now() - start;
  assert(sum == 499500);
  assert(took >= chrono::duration());  // never negative on this clock
}

// example: system_clock::now
void system_now() safe {
  auto now = chrono::system_clock::now();
  auto year_2020 = chrono::parse_utc("2020-01-01T00:00:00Z").or_panic();
  assert(now > year_2020);
}
// end

int main() {
  duration_construct(); make_nanoseconds(); make_microseconds();
  make_milliseconds(); make_seconds(); make_minutes(); make_hours();
  duration_count(); duration_to_microseconds(); duration_to_milliseconds();
  duration_to_seconds(); duration_to_seconds_double(); duration_plus();
  duration_minus(); duration_times(); duration_divide(); duration_checked();
  duration_equal();
  duration_less(); duration_display(); time_point_construct();
  time_point_since_epoch(); time_point_minus(); time_point_plus();
  time_point_equal(); time_point_less(); steady_now(); system_now();
}
