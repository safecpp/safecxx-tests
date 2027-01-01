// Dates and times of day in UTC from the system clock's points and back,
// RFC 3339 text, days of the week, and the text of a duration.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;
using chrono::date_time;
using std2::string_view;
using point = chrono::time_point<chrono::system_clock>;

constexpr point at(std::int64_t ns) safe { return point(chrono::duration(ns)); }
constexpr point at_seconds(std::int64_t s) safe { return point(chrono::seconds(s)); }

template<class T>
void shows(const T^ x, string_view want) safe {
  std2::string got = std2::display_string(x);
  if (!(got.str() == want)) std2::println("got {} want {}", got, want);
  CHECK(got.str() == want);
}

void known_dates() safe {
  shows(at(0), "1970-01-01T00:00:00Z");
  shows(at_seconds(951782400), "2000-02-29T00:00:00Z");
  shows(at_seconds(4107542399), "2100-02-28T23:59:59Z");
  shows(at_seconds(4107542400), "2100-03-01T00:00:00Z");
  shows(at(-1), "1969-12-31T23:59:59.999999999Z");
  shows(at(1500000000), "1970-01-01T00:00:01.5Z");
  shows(at(1000), "1970-01-01T00:00:00.000001Z");
  // The ends of the range.
  shows(at(std::numeric_limits<std::int64_t>::max()), "2262-04-11T23:47:16.854775807Z");
  shows(at(std::numeric_limits<std::int64_t>::min()), "1677-09-21T00:12:43.145224192Z");
}

// Every day in the range is one after the last, converts back, and has the
// next day of the week.
void every_day() safe {
  date_time last = chrono::to_utc(at_seconds(-106751 * 86400ll));
  std::uint64_t week = static_cast<std::uint64_t>(chrono::weekday_of(last));
  for (std::int64_t day = -106750; day <= 106750; ++day) {
    point p = at_seconds(day * 86400 + 86399);
    date_time d = chrono::to_utc(p);
    CHECK(d.is_valid());
    CHECK(chrono::from_utc(d).or_panic() == p);
    if (d.day == 1) {
      CHECK_EQ(last.day, date_time::days_in_month(last.year, last.month));
      CHECK(d.month == last.month + 1 || (d.month == 1 && last.month == 12 && d.year == last.year + 1));
    } else {
      CHECK(d.day == last.day + 1 && d.month == last.month && d.year == last.year);
    }
    week = (week + 1) % 7;
    CHECK_EQ(static_cast<std::uint64_t>(chrono::weekday_of(d)), week);
    last = d;
  }
  CHECK(chrono::weekday_of(date_time{1970}) == chrono::weekday::thursday);
  CHECK(chrono::weekday_of(date_time{2026, 12, 24}) == chrono::weekday::thursday);
  shows(chrono::weekday_of(date_time{2000, 2, 29}), "Tuesday");
}

constexpr void invalid() safe {
  CHECK(chrono::from_utc(date_time{2023, 2, 29}).is_none());
  CHECK(chrono::from_utc(date_time{1900, 2, 29}).is_none());
  CHECK(chrono::from_utc(date_time{2024, 2, 29}).is_some());
  CHECK(chrono::from_utc(date_time{2024, 0, 1}).is_none());
  CHECK(chrono::from_utc(date_time{2024, 13, 1}).is_none());
  CHECK(chrono::from_utc(date_time{2024, 1, 0}).is_none());
  CHECK(chrono::from_utc(date_time{2024, 1, 1, 24}).is_none());
  CHECK(chrono::from_utc(date_time{2024, 1, 1, 0, 60}).is_none());
  CHECK(chrono::from_utc(date_time{2024, 1, 1, 0, 0, 60}).is_none());
  CHECK(chrono::from_utc(date_time{2024, 1, 1, 0, 0, 0, 1000000000}).is_none());
  CHECK(chrono::from_utc(date_time{2300}).is_none());
  CHECK(chrono::from_utc(date_time{1600}).is_none());
  CHECK(chrono::from_utc(date_time{std::numeric_limits<std::int32_t>::max()}).is_none());
  CHECK(chrono::from_utc(date_time{std::numeric_limits<std::int32_t>::min()}).is_none());
  // The last and the first moment a time_point holds, and one past each.
  CHECK(chrono::from_utc(date_time{2262, 4, 11, 23, 47, 16, 854775807}).is_some());
  CHECK(chrono::from_utc(date_time{2262, 4, 11, 23, 47, 16, 854775808}).is_none());
  CHECK(chrono::from_utc(date_time{1677, 9, 21, 0, 12, 43, 145224192}).is_some());
  CHECK(chrono::from_utc(date_time{1677, 9, 21, 0, 12, 43, 145224191}).is_none());
  CHECK(date_time{2024, 1, 2} < date_time{2024, 2, 1});
  CHECK(date_time{2024, 1, 2} == date_time{2024, 1, 2});
}

void parsing() safe {
  auto same = [](string_view text, string_view want) safe {
    shows(chrono::parse_utc(text).or_panic(), want);
  };
  same("2026-12-24T10:30:00Z", "2026-12-24T10:30:00Z");
  same("2026-12-24 10:30:00.250z", "2026-12-24T10:30:00.25Z");
  same("2026-12-24t10:30:00.1234567899Z", "2026-12-24T10:30:00.123456789Z");
  same("2026-12-24T00:30:00+01:00", "2026-12-23T23:30:00Z");
  same("2026-12-24T23:30:00-01:30", "2026-12-25T01:00:00Z");
  [string_view; 18] bad {
    "", "2026-12-24", "2026-12-24T10:30:00", "2026-12-24T10:30:00.Z", "2026-12-24T10:30:00.5",
    "2026-12-24T10:30:60Z", "2026-02-29T10:30:00Z", "2026-12-24T10:30:00Zx", "2026-12-24T10:30:00+0100",
    "2026-12-24T10:30:00+24:00", "2026-12-24T10:30:00+", "2026/12/24T10:30:00Z", "x026-12-24T10:30:00Z",
    "2026-12-24T-1:30:00Z", "2026-12-24T10:30:00+01:60", "9999-12-31T23:59:59Z",
    "2026-12-24T10:30:0éZ", "2262-04-11T23:47:16.854775807-00:01"
  };
  for (std::size_t i = 0; i < 18; ++i) {
    if (chrono::parse_utc(bad[i]).is_some()) std2::println("accepted {}", bad[i]);
    CHECK(chrono::parse_utc(bad[i]).is_none());
  }
}

void durations() safe {
  shows(chrono::seconds(0), "0ns");
  shows(chrono::nanoseconds(999), "999ns");
  shows(chrono::nanoseconds(1500), "1.5µs");
  shows(chrono::milliseconds(20), "20ms");
  shows(chrono::milliseconds(-1500), "-1.5s");
  shows(chrono::nanoseconds(1000000001), "1.000000001s");
  shows(chrono::nanoseconds(std::numeric_limits<std::int64_t>::min()), "-9223372036.854775808s");
  CHECK(std2::format("{:>6}", chrono::seconds(2)).str() == string_view("    2s"));
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(invalid);

int main() safe {
  known_dates();
  every_day();
  invalid();
  parsing();
  durations();
  return 0;
}
