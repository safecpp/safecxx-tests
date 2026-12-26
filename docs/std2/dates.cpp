// The examples of spec/std2-guide/dates.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: date_time
void date_time_construct() safe {
  chrono::date_time meeting{2026, 12, 24, 10, 30};
  assert(meeting.month == 12 && meeting.minute == 30 && meeting.second == 0);
  chrono::date_time new_year{2027};  // 1 January at midnight
  assert(new_year.month == 1 && new_year.day == 1 && new_year.hour == 0);
}

// example: date_time::is_leap_year
void leap_year() safe {
  assert(chrono::date_time::is_leap_year(2024));
  assert(!chrono::date_time::is_leap_year(2026));
  assert(!chrono::date_time::is_leap_year(1900));
  assert(chrono::date_time::is_leap_year(2000));
}

// example: date_time::days_in_month
void month_length() safe {
  assert(chrono::date_time::days_in_month(2024, 2) == 29);
  assert(chrono::date_time::days_in_month(2026, 4) == 30);
  assert(chrono::date_time::days_in_month(2026, 13) == 0);
}

// example: date_time::is_valid
void date_is_valid() safe {
  chrono::date_time leap_day{2024, 2, 29};
  chrono::date_time no_such_day{2026, 2, 29};
  assert(leap_day.is_valid());
  assert(!no_such_day.is_valid());
}

// example: date_time::operator==
void date_equal() safe {
  chrono::date_time a{2026, 12, 24};
  chrono::date_time b{2026, 12, 24, 10};
  assert(a != b);
  b.hour = 0;
  assert(a == b);
}

// example: date_time::operator<
void date_less() safe {
  chrono::date_time christmas_eve{2026, 12, 24};
  chrono::date_time new_year{2027, 1, 1};
  assert(christmas_eve < new_year);
  assert(new_year >= christmas_eve);
}

// example: date_time::cmp
void date_cmp() safe {
  chrono::date_time morning{2026, 12, 24, 9};
  chrono::date_time evening{2026, 12, 24, 21};
  assert(morning.cmp(evening) == ordering::less);
  assert(evening.cmp(evening) == ordering::equal);
}

// example: to_utc
void point_to_utc() safe {
  chrono::time_point<chrono::system_clock> t(chrono::hours(24) + chrono::minutes(5));
  chrono::date_time d = chrono::to_utc(t);
  assert((d == chrono::date_time{1970, 1, 2, 0, 5}));
}

// example: from_utc
void date_from_utc() safe {
  auto t = chrono::from_utc(chrono::date_time{1970, 1, 2}).or_panic();
  assert(t.time_since_epoch() == chrono::hours(24));
  assert(chrono::from_utc(chrono::date_time{2026, 2, 29}).is_none());
}

// example: weekday_of
void day_of_week() safe {
  assert(chrono::weekday_of(chrono::date_time{2026, 12, 24}) == chrono::weekday::thursday);
}

// example: parse_utc
void parse_date() safe {
  auto noon = chrono::parse_utc("2026-12-24T12:00:00Z").or_panic();
  auto noon_in_paris = chrono::parse_utc("2026-12-24T12:00:00+01:00").or_panic();
  assert(noon - noon_in_paris == chrono::hours(1));
  assert(chrono::parse_utc("24 December 2026").is_none());
}

// example: weekday
void weekday_values() safe {
  chrono::weekday day = chrono::weekday::saturday;
  bool weekend = day == chrono::weekday::saturday || day == chrono::weekday::sunday;
  assert(weekend);
  assert(format("{}", day) == "Saturday");
}

// example: date display
void date_display() safe {
  chrono::date_time d{2026, 12, 24, 10, 30};
  assert(format("{}", d) == "2026-12-24T10:30:00Z");
  chrono::time_point<chrono::system_clock> t(chrono::milliseconds(1250));
  assert(format("{}", t) == "1970-01-01T00:00:01.25Z");
}
// end

int main() {
  date_time_construct(); leap_year(); month_length(); date_is_valid();
  date_equal(); date_less(); date_cmp(); point_to_utc(); date_from_utc();
  day_of_week(); parse_date(); weekday_values(); date_display();
}
