// The members of optional, expected, string_view and pair that the other
// tests leave out of constant expressions: the ones that take a callable,
// the ones that give a borrow of the value, the ones that change an optional
// in place, the comparisons of string_view and pair, text in the other
// character types, bytes of numbers, dates and points of the clock. Every check runs in a constant expression as well as in
// the program.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -O1 -Wno-deprecated-declarations %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using namespace std2::literals;

constexpr std2::optional<int> some(int v) safe { return .some(v); }
constexpr std2::optional<int> none() safe { return .none; }
constexpr std2::expected<int, char> ok(int v) safe { return .ok(v); }
constexpr std2::expected<int, char> err(char e) safe { return .err(e); }

constexpr void optional_callables() safe {
  CHECK(some(3).unwrap_or_else([]() safe { return 9; }) == 3);
  CHECK(none().unwrap_or_else([]() safe { return 9; }) == 9);
  std2::expected<int, char> a = some(3).ok_or_else([]() safe { return 'e'; });
  CHECK(a.is_ok());
  std2::expected<int, char> b = none().ok_or_else([]() safe { return 'e'; });
  CHECK((rel b).err_or_panic() == 'e');
  // The deprecated name for or_panic.
  CHECK(some(4).unwrap() == 4);
}

constexpr void optional_borrows() safe {
  std2::optional<int> o = .some(5);
  CHECK(*o.as_ref().or_panic() == 5);
  {
    std2::optional<int^> m = mut o.as_mut();
    *(rel m).or_panic() = 6;
  }
  CHECK(o.unwrap_or(0) == 6);
  std2::optional<int> n = .none;
  CHECK(n.as_ref().is_none());
  CHECK(mut n.as_mut().is_none());
}

constexpr void optional_in_place() safe {
  std2::optional<int> o = .none;
  CHECK(mut o.replace(1).is_none());
  CHECK(mut o.replace(2).unwrap_or(0) == 1);
  *mut o.insert(3) += 10;
  CHECK(o.unwrap_or(0) == 13);
  // get_or_insert keeps a value that is there, and puts one in otherwise.
  CHECK(*mut o.get_or_insert(99) == 13);
  std2::optional<int> empty = .none;
  CHECK(*mut empty.get_or_insert(99) == 99);
  CHECK(empty.is_some());
}

constexpr void optional_pairs() safe {
  std2::optional<std2::pair<int, char>> both = some(1).zip(std2::optional<char>(.some('x')));
  CHECK(both.is_some());
  std2::pair<int, char> p = (rel both).or_panic();
  CHECK(p.first == 1 && p.second == 'x');
  CHECK(some(1).zip(std2::optional<char>(.none)).is_none());
  CHECK(none().zip(std2::optional<char>(.some('x'))).is_none());
}

constexpr void expected_callables() safe {
  CHECK(ok(3).unwrap_or_else([](char) safe { return 9; }) == 3);
  CHECK(err('e').unwrap_or_else([](char e) safe { return e == 'e' ? 9 : 0; }) == 9);
  std2::expected<int, int> recovered =
      err('e').or_else([](char e) safe -> std2::expected<int, int> { return .ok(e + 1); });
  CHECK((rel recovered).or_panic() == 'f');
  std2::expected<int, int> kept =
      ok(3).or_else([](char) safe -> std2::expected<int, int> { return .err(0); });
  CHECK((rel kept).or_panic() == 3);
  // The deprecated names for or_panic and err_or_panic.
  CHECK(ok(4).unwrap() == 4);
  CHECK(err('z').unwrap_err() == 'z');
}

constexpr void expected_parts() safe {
  CHECK(ok(3).ok_().unwrap_or(0) == 3);
  CHECK(ok(3).err_().is_none());
  CHECK(err('e').err_().unwrap_or('-') == 'e');
  CHECK(err('e').ok_().is_none());
  std2::expected<int, char> r = .ok(5);
  CHECK(*r.as_ref().or_panic() == 5);
  {
    std2::expected<int^, char^> m = mut r.as_mut();
    *(rel m).or_panic() = 6;
  }
  CHECK((cpy r).or_panic() == 6);
  std2::expected<int, char> e = .err('e');
  CHECK(*e.as_ref().err_or_panic() == 'e');
  {
    std2::expected<int^, char^> m = mut e.as_mut();
    *(rel m).err_or_panic() = 'f';
  }
  CHECK((cpy e).err_or_panic() == 'f');
}

constexpr void text_members() safe {
  std2::string_view s = "hello";
  CHECK(s.checked_substr(1, 3).or_panic() == "ell");
  CHECK(s.checked_substr(5).or_panic().empty());
  CHECK(s.checked_substr(6).is_none());
  std2::string_view t = s;
  mut t.remove_prefix(2);
  CHECK(t == "llo");
  mut t.remove_suffix(1);
  CHECK(t == "ll");
  std2::string_view a = "abc", b = "abd", c = "abc";
  CHECK(b > a);
  CHECK(!(a > c));
  CHECK(a <= c);
  CHECK(a <= b);
  CHECK(!(b <= a));
  CHECK(a >= c);
  CHECK(b >= a);
  CHECK(!(a >= b));
  // A view of part of a character is refused.
  std2::string_view accented = "h\u00e9";
  CHECK(accented.size() == 3);
  CHECK(accented.checked_substr(0, 2).is_none());
  [char; 2] good{'o', 'k'};
  [char; 2] bad{'o', static_cast<char>(0xff)};
  const [char; dyn]^ good_units = ^const good;
  const [char; dyn]^ bad_units = ^const bad;
  CHECK(std2::string_view::is_valid_utf(good_units));
  CHECK(!std2::string_view::is_valid_utf(bad_units));
}

constexpr void other_characters() safe {
  std2::u8string_view u = u8"h\u00e9";
  CHECK(u.size() == 3);
  std2::u16string_view u16 = u"h\u00e9";
  CHECK(u16.size() == 2);
  std2::u32string_view u32 = U"h\u00e9";
  CHECK(u32.size() == 2);
  std2::wstring_view w = L"ab";
  CHECK(w.size() == 2);
  // The literals that give views.
  CHECK("ab"sv2.size() == 2);
  CHECK(u8"h\u00e9"sv2 == u);
  CHECK(u"h\u00e9"sv2 == u16);
  CHECK(U"h\u00e9"sv2 == u32);
  CHECK(L"ab"sv2 == w);
  // Views that differ in one unit, which the wider types compare a unit at
  // a time in a constant expression.
  CHECK(!(u"ab"sv2 == u"ac"sv2));
  CHECK(!(U"ab"sv2 == U"bb"sv2));
  CHECK(!(L"ab"sv2 == L"ac"sv2));
  CHECK(!(u8"ab"sv2 == u8"ac"sv2));
  CHECK(u"ab"sv2 != u"ac"sv2);
  CHECK(!(u"ab"sv2 == u"abc"sv2));
}

constexpr void pairs() safe {
  std2::pair<int, char> a(1, 'x'), same(1, 'x'), later(1, 'y');
  std2::pair<int, char> copy(^const a);
  CHECK(copy == a);
  CHECK(later > a);
  CHECK(!(a > same));
  CHECK(a <= same);
  CHECK(a <= later);
  CHECK(!(later <= a));
}

constexpr void dropping() safe {
  // forget takes a value and does nothing with it.
  std2::forget(5);
  std2::forget(some(5));
}

constexpr void numbers_and_bytes() safe {
  CHECK(std2::abs(-5) == 5);
  CHECK(std2::abs(5) == 5);
  CHECK(std2::abs(-2.5) == 2.5);
  [unsigned char; 4] le = std2::to_le_bytes(0x01020304);
  CHECK(le[0] == 4 && le[3] == 1);
  CHECK(std2::from_le_bytes<int>(le) == 0x01020304);
  [unsigned char; 4] be{1, 2, 3, 4};
  CHECK(std2::from_be_bytes<int>(be) == 0x01020304);
  // The machine's own order is one of the two.
  int native = std2::from_ne_bytes<int>(be);
  CHECK(native == 0x01020304 || native == 0x04030201);
}

constexpr void array_pieces() safe {
  [int; 5] a{1, 2, 3, 4, 5};
  {
    const [int; dyn]^ middle = std2::subslice(^const a, 1, 4);
    CHECK((*middle)~length == 3 && middle[0] == 2 && middle[2] == 4);
  }
  {
    [int; dyn]^ tail = std2::subslice(^a, 3, 5);
    tail[0] = 9;
  }
  CHECK(a[3] == 9);
}

constexpr void dates() safe {
  using std2::chrono::date_time;
  date_time a{2026, 12, 31}, same{2026, 12, 31}, later{2027, 1, 1};
  CHECK(a == same);
  CHECK(a < later);
  CHECK(a <= same && a <= later && !(later <= a));
  CHECK(later > a && !(a > same));
  CHECK(a >= same && later >= a && !(a >= later));
  // A point of the clock and the date it is, both ways.
  std2::chrono::time_point<std2::chrono::system_clock> new_year(
      std2::chrono::seconds(1798761600));
  date_time d = std2::chrono::to_utc(new_year);
  CHECK(d == later);
  CHECK(std2::chrono::from_utc(later).or_panic() == new_year);
  // Before 1970, where the count of seconds is negative.
  date_time old = std2::chrono::to_utc(
      std2::chrono::time_point<std2::chrono::system_clock>(std2::chrono::seconds(-1)));
  CHECK(old.year == 1969 && old.month == 12 && old.day == 31 && old.second == 59);
  CHECK(date_time::is_leap_year(2000) && !date_time::is_leap_year(1900));
  CHECK(date_time::days_in_month(2024, 2) == 29 && date_time::days_in_month(2023, 13) == 0);
}

constexpr void time_points() safe {
  using T = std2::chrono::time_point<std2::chrono::system_clock>;
  T a(std2::chrono::seconds(1)), same(std2::chrono::seconds(1)), later(std2::chrono::seconds(2));
  CHECK(impl<T, std2::equal>::eq(a, same));
  CHECK(!impl<T, std2::equal>::eq(a, later));
  CHECK(impl<T, std2::ordered>::cmp(a, later) == std2::ordering::less);
  T copy = impl<T, std2::cloneable>::clone(a);
  CHECK(impl<T, std2::equal>::eq(copy, a));
}

ALSO_CONSTANT(numbers_and_bytes);
ALSO_CONSTANT(array_pieces);
ALSO_CONSTANT(dates);
ALSO_CONSTANT(time_points);
ALSO_CONSTANT(optional_callables);
ALSO_CONSTANT(optional_borrows);
ALSO_CONSTANT(optional_in_place);
ALSO_CONSTANT(optional_pairs);
ALSO_CONSTANT(expected_callables);
ALSO_CONSTANT(expected_parts);
ALSO_CONSTANT(text_members);
ALSO_CONSTANT(other_characters);
ALSO_CONSTANT(pairs);
ALSO_CONSTANT(dropping);

int main() safe {
  numbers_and_bytes();
  array_pieces();
  dates();
  time_points();
  optional_callables();
  optional_borrows();
  optional_in_place();
  optional_pairs();
  expected_callables();
  expected_parts();
  text_members();
  other_characters();
  pairs();
  dropping();
  return 0;
}
