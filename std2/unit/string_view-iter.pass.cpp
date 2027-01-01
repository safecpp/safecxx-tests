// The iterators of std2::basic_string_view: split, lines and chars (with
// position), stepped with next().
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

// The next piece must be `want`.
constexpr void expect(std2::basic_string_split<char>^ it, std2::string_view want) safe {
  auto got = it.next();
  CHECK(got.is_some());
  CHECK((rel got).or_panic() == want);
}

constexpr void expect_line(std2::basic_string_lines<char>^ it, std2::string_view want) safe {
  auto got = it.next();
  CHECK(got.is_some());
  CHECK((rel got).or_panic() == want);
}

constexpr void split_basic() safe {
  auto it = std2::string_view("a,b,c").split(",");
  expect(^it, "a");
  expect(^it, "b");
  expect(^it, "c");
  CHECK(mut it.next().is_none());
  CHECK(mut it.next().is_none());   // stays finished
}

constexpr void split_empty_pieces() safe {
  auto it = std2::string_view(",a,,b,").split(",");
  expect(^it, "");
  expect(^it, "a");
  expect(^it, "");
  expect(^it, "b");
  expect(^it, "");
  CHECK(mut it.next().is_none());

  auto only = std2::string_view(",").split(",");
  expect(^only, "");
  expect(^only, "");
  CHECK(mut only.next().is_none());
}

constexpr void split_no_separator() safe {
  auto it = std2::string_view("whole").split(",");
  expect(^it, "whole");
  CHECK(mut it.next().is_none());
  // Empty text is one empty piece.
  auto e = std2::string_view("").split(",");
  expect(^e, "");
  CHECK(mut e.next().is_none());
}

constexpr void split_long_separator() safe {
  auto it = std2::string_view("one => two => three").split(" => ");
  expect(^it, "one");
  expect(^it, "two");
  expect(^it, "three");
  CHECK(mut it.next().is_none());
  // A separator longer than the text, and one equal to it.
  auto longer = std2::string_view("ab").split("abc");
  expect(^longer, "ab");
  CHECK(mut longer.next().is_none());
  auto equal = std2::string_view("ab").split("ab");
  expect(^equal, "");
  expect(^equal, "");
  CHECK(mut equal.next().is_none());
  // Matches don't overlap: "aaa" at "aa" is "" and "a".
  auto overlap = std2::string_view("aaa").split("aa");
  expect(^overlap, "");
  expect(^overlap, "a");
  CHECK(mut overlap.next().is_none());
}

void split_multibyte() safe {
  auto it = std2::string_view("aébé").split("é");
  expect(^it, "a");
  expect(^it, "b");
  expect(^it, "");
  CHECK(mut it.next().is_none());
  auto w = std2::u16string_view(u"x\U0001f600y").split(u"\U0001f600");
  CHECK(mut w.next().or_panic() == std2::u16string_view(u"x"));
  CHECK(mut w.next().or_panic() == std2::u16string_view(u"y"));
  CHECK(mut w.next().is_none());
  auto u = std2::u32string_view(U"1-2").split(U"-");
  CHECK(mut u.next().or_panic() == std2::u32string_view(U"1"));
  CHECK(mut u.next().or_panic() == std2::u32string_view(U"2"));
  CHECK(mut u.next().is_none());
}

// The pieces are views into the text that was split.
constexpr void split_views_text() safe {
  std2::string_view text = "ab,cd";
  auto it = text.split(",");
  std2::string_view first = mut it.next().or_panic();
  std2::string_view second = mut it.next().or_panic();
  unsafe { CHECK(first.data() == text.data()); }
  unsafe { CHECK(second.data() == text.data() + 3); }
}

constexpr void lines_basic() safe {
  auto it = std2::string_view("one\ntwo\nthree").lines();
  expect_line(^it, "one");
  expect_line(^it, "two");
  expect_line(^it, "three");
  CHECK(mut it.next().is_none());
  CHECK(mut it.next().is_none());
}

constexpr void lines_endings() safe {
  // A final line ending adds no empty line; "\r\n" is one ending.
  auto it = std2::string_view("a\r\nb\n\nc\n").lines();
  expect_line(^it, "a");
  expect_line(^it, "b");
  expect_line(^it, "");
  expect_line(^it, "c");
  CHECK(mut it.next().is_none());
  // A carriage return that isn't before a line feed belongs to the line.
  auto cr = std2::string_view("a\rb\nc\r").lines();
  expect_line(^cr, "a\rb");
  expect_line(^cr, "c\r");
  CHECK(mut cr.next().is_none());
  auto only = std2::string_view("\n").lines();
  expect_line(^only, "");
  CHECK(mut only.next().is_none());
  auto crlf = std2::string_view("\r\n").lines();
  expect_line(^crlf, "");
  CHECK(mut crlf.next().is_none());
  auto two = std2::string_view("\n\n").lines();
  expect_line(^two, "");
  expect_line(^two, "");
  CHECK(mut two.next().is_none());
}

void lines_empty_and_single() safe {
  auto e = std2::string_view("").lines();
  CHECK(mut e.next().is_none());
  auto one = std2::string_view("no ending").lines();
  expect_line(^one, "no ending");
  CHECK(mut one.next().is_none());
  auto w = std2::u16string_view(u"a\r\né").lines();
  CHECK(mut w.next().or_panic() == std2::u16string_view(u"a"));
  CHECK(mut w.next().or_panic() == std2::u16string_view(u"é"));
  CHECK(mut w.next().is_none());
  auto u = std2::u32string_view(U"x\ny").lines();
  CHECK(mut u.next().or_panic() == std2::u32string_view(U"x"));
  CHECK(mut u.next().or_panic() == std2::u32string_view(U"y"));
  CHECK(mut u.next().is_none());
}

constexpr void chars_utf8() safe {
  // One, two, three and four bytes, with the first and last value of each
  // length.
  auto it = std2::string_view("a\u007f\u0080߿ࠀ￿\U00010000\U0010ffff").chars();
  char32_t want[8] = { U'a', 0x7f, 0x80, 0x7ff, 0x800, 0xffff, 0x10000, 0x10ffff };
  std::size_t at[8] = { 0, 1, 2, 4, 6, 9, 12, 16 };
  for (int i = 0; i < 8; ++i) {
    CHECK_EQ(it.position(), at[i]);
    auto c = mut it.next();
    CHECK(c.is_some());
    CHECK_EQ((rel c).or_panic(), want[i]);
  }
  CHECK_EQ(it.position(), 20u);
  CHECK(mut it.next().is_none());
  CHECK(mut it.next().is_none());
  CHECK_EQ(it.position(), 20u);
}

constexpr void chars_wide() safe {
  auto it = std2::u16string_view(u"a퟿\U00010000\U0010ffff").chars();
  char32_t want[5] = { U'a', 0xd7ff, 0xe000, 0x10000, 0x10ffff };
  std::size_t at[5] = { 0, 1, 2, 3, 5 };
  for (int i = 0; i < 5; ++i) {
    CHECK_EQ(it.position(), at[i]);
    CHECK_EQ(mut it.next().or_panic(), want[i]);
  }
  CHECK_EQ(it.position(), 7u);
  CHECK(mut it.next().is_none());

  auto u = std2::u32string_view(U"a\U0010ffff").chars();
  CHECK_EQ(mut u.next().or_panic(), U'a');
  CHECK_EQ(u.position(), 1u);
  CHECK_EQ(mut u.next().or_panic(), char32_t(0x10ffff));
  CHECK(mut u.next().is_none());

  auto w = std2::wstring_view(L"ab").chars();
  CHECK_EQ(mut w.next().or_panic(), U'a');
  CHECK_EQ(mut w.next().or_panic(), U'b');
  CHECK(mut w.next().is_none());

  auto u8 = std2::u8string_view(u8"€!").chars();
  CHECK_EQ(mut u8.next().or_panic(), char32_t(0x20ac));
  CHECK_EQ(u8.position(), 3u);
  CHECK_EQ(mut u8.next().or_panic(), U'!');
  CHECK(mut u8.next().is_none());
}

constexpr void chars_empty() safe {
  auto it = std2::string_view("").chars();
  CHECK_EQ(it.position(), 0u);
  CHECK(mut it.next().is_none());
}

// Counting characters, the usual use.
constexpr void chars_count() safe {
  auto it = std2::string_view("naïve \U0001f600").chars();
  std::size_t n = 0;
  for (;;) {
    auto c = mut it.next();
    if (c.is_none()) break;
    ++n;
  }
  CHECK_EQ(n, 7u);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(split_basic);
ALSO_CONSTANT(split_empty_pieces);
ALSO_CONSTANT(split_no_separator);
ALSO_CONSTANT(split_long_separator);
ALSO_CONSTANT(split_views_text);
ALSO_CONSTANT(lines_basic);
ALSO_CONSTANT(lines_endings);
ALSO_CONSTANT(chars_utf8);
ALSO_CONSTANT(chars_wide);
ALSO_CONSTANT(chars_empty);
ALSO_CONSTANT(chars_count);

int main() safe {
  split_basic();
  split_empty_pieces();
  split_no_separator();
  split_long_separator();
  split_multibyte();
  split_views_text();
  lines_basic();
  lines_endings();
  lines_empty_and_single();
  chars_utf8();
  chars_wide();
  chars_empty();
  chars_count();
  return 0;
}
