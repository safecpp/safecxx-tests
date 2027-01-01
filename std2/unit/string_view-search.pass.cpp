// std2::basic_string_view searching and cutting: find (text and single
// unit), rfind, contains, starts_with, ends_with, find_first_of,
// find_last_of, substr, trim, trim_start, trim_end.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

constexpr std::size_t npos = std2::string_view::npos;

constexpr void find_text() safe {
  std2::string_view v = "one two one";
  CHECK_EQ(v.find("one"), 0u);
  CHECK_EQ(v.find("two"), 4u);
  CHECK_EQ(v.find("one", 1), 8u);
  CHECK_EQ(v.find("one", 8), 8u);
  CHECK_EQ(v.find("one", 9), npos);
  CHECK_EQ(v.find("three"), npos);
  CHECK_EQ(v.find("one two one"), 0u);
  CHECK_EQ(v.find("one two one!"), npos);   // longer than the text
  CHECK_EQ(v.find("e"), 2u);
  CHECK_EQ(v.find("e", 3), 10u);            // the last unit
  // Positions at and past the end.
  CHECK_EQ(v.find("one", 11), npos);
  CHECK_EQ(v.find("one", 100), npos);
  CHECK_EQ(v.find("one", npos), npos);
}

constexpr void find_empty_needle() safe {
  std2::string_view v = "abc";
  CHECK_EQ(v.find(""), 0u);
  CHECK_EQ(v.find("", 2), 2u);
  CHECK_EQ(v.find("", 3), 3u);
  CHECK_EQ(v.find("", 4), npos);
  CHECK_EQ(std2::string_view("").find(""), 0u);
  CHECK_EQ(std2::string_view("").find("a"), npos);
}

constexpr void find_overlapping() safe {
  std2::string_view v = "aaaa";
  CHECK_EQ(v.find("aa"), 0u);
  CHECK_EQ(v.find("aa", 1), 1u);
  CHECK_EQ(v.find("aa", 2), 2u);
  CHECK_EQ(v.find("aa", 3), npos);
  // A match that fails late restarts one unit on.
  CHECK_EQ(std2::string_view("aab aaab").find("aaab"), 4u);
  CHECK_EQ(std2::string_view("ababac").find("abac"), 2u);
}

constexpr void find_multibyte() safe {
  std2::string_view v = "aé€bé";
  CHECK_EQ(v.find("é"), 1u);
  CHECK_EQ(v.find("é", 2), 7u);
  CHECK_EQ(v.find("€"), 3u);
  CHECK_EQ(v.find("b"), 6u);
  std2::u16string_view w = u"x\U0001f600y\U0001f600";
  CHECK_EQ(w.find(u"\U0001f600"), 1u);
  CHECK_EQ(w.find(u"\U0001f600", 2), 4u);
  CHECK_EQ(w.find(u"y"), 3u);
  std2::u32string_view u = U"x\U0001f600y";
  CHECK_EQ(u.find(U"\U0001f600y"), 1u);
  CHECK_EQ(u.find(U"z"), std2::u32string_view::npos);
}

constexpr void find_unit() safe {
  std2::string_view v = "a,b,c";
  CHECK_EQ(v.find(','), 1u);
  CHECK_EQ(v.find(',', 1), 1u);
  CHECK_EQ(v.find(',', 2), 3u);
  CHECK_EQ(v.find(',', 4), npos);
  CHECK_EQ(v.find('a'), 0u);
  CHECK_EQ(v.find('c'), 4u);
  CHECK_EQ(v.find('x'), npos);
  CHECK_EQ(v.find(',', 100), npos);
  CHECK_EQ(std2::string_view("").find('a'), npos);
  CHECK_EQ(std2::u16string_view(u"ab").find(u'b'), 1u);
  CHECK_EQ(std2::u32string_view(U"ab").find(U'b'), 1u);
}

constexpr void rfind() safe {
  std2::string_view v = "one two one";
  CHECK_EQ(v.rfind("one"), 8u);
  CHECK_EQ(v.rfind("two"), 4u);
  CHECK_EQ(v.rfind("o"), 8u);
  CHECK_EQ(v.rfind("one two one"), 0u);
  CHECK_EQ(v.rfind("x"), npos);
  CHECK_EQ(v.rfind("one two one!"), npos);
  CHECK_EQ(v.rfind(""), 11u);
  CHECK_EQ(std2::string_view("").rfind(""), 0u);
  CHECK_EQ(std2::string_view("").rfind("a"), npos);
  CHECK_EQ(std2::string_view("aaaa").rfind("aa"), 2u);
  CHECK_EQ(std2::string_view("abc").rfind("a"), 0u);
  CHECK_EQ(std2::u16string_view(u"\U0001f600a\U0001f600").rfind(u"\U0001f600"), 3u);
}

constexpr void contains() safe {
  std2::string_view v = "hello";
  CHECK(v.contains("ell"));
  CHECK(v.contains("hello"));
  CHECK(v.contains(""));
  CHECK(v.contains("o"));
  CHECK(!v.contains("hello!"));
  CHECK(!v.contains("xyz"));
  CHECK(std2::string_view("").contains(""));
  CHECK(!std2::string_view("").contains("a"));
}

constexpr void starts_with() safe {
  std2::string_view v = "prefix and more";
  CHECK(v.starts_with("prefix"));
  CHECK(v.starts_with("p"));
  CHECK(v.starts_with(""));
  CHECK(v.starts_with("prefix and more"));
  CHECK(!v.starts_with("prefix and more!"));
  CHECK(!v.starts_with("refix"));
  CHECK(!v.starts_with("prefiX"));
  CHECK(std2::string_view("").starts_with(""));
  CHECK(!std2::string_view("").starts_with("a"));
  CHECK(std2::u32string_view(U"\U0001f600a").starts_with(U"\U0001f600"));
}

constexpr void ends_with() safe {
  std2::string_view v = "some text.cpp";
  CHECK(v.ends_with(".cpp"));
  CHECK(v.ends_with("p"));
  CHECK(v.ends_with(""));
  CHECK(v.ends_with("some text.cpp"));
  CHECK(!v.ends_with("!some text.cpp"));
  CHECK(!v.ends_with(".cp"));
  CHECK(!v.ends_with(".cpP"));
  CHECK(std2::string_view("").ends_with(""));
  CHECK(!std2::string_view("").ends_with("a"));
  CHECK(std2::u16string_view(u"a\U0001f600").ends_with(u"\U0001f600"));
}

constexpr void first_and_last_of() safe {
  std2::string_view v = "key = value; x";
  CHECK_EQ(v.find_first_of("=;"), 4u);
  CHECK_EQ(v.find_first_of("=;", 5), 11u);
  CHECK_EQ(v.find_first_of("=;", 12), npos);
  CHECK_EQ(v.find_first_of(";="), 4u);
  CHECK_EQ(v.find_first_of("k"), 0u);
  CHECK_EQ(v.find_first_of("#"), npos);
  CHECK_EQ(v.find_first_of(""), npos);
  CHECK_EQ(v.find_first_of("=", 100), npos);
  CHECK_EQ(v.find_last_of("=;"), 11u);
  CHECK_EQ(v.find_last_of("x"), 13u);
  CHECK_EQ(v.find_last_of("k"), 0u);
  CHECK_EQ(v.find_last_of("#"), npos);
  CHECK_EQ(v.find_last_of(""), npos);
  CHECK_EQ(std2::string_view("").find_first_of("a"), npos);
  CHECK_EQ(std2::string_view("").find_last_of("a"), npos);
  CHECK_EQ(std2::u16string_view(u"a-b").find_first_of(u"-+"), 1u);
  CHECK_EQ(std2::u16string_view(u"a-b+").find_last_of(u"-+"), 3u);
}

constexpr void substr() safe {
  std2::string_view v = "hello world";
  CHECK(v.substr(0, 5) == std2::string_view("hello"));
  CHECK(v.substr(6, 5) == std2::string_view("world"));
  CHECK(v.substr(6) == std2::string_view("world"));
  CHECK(v.substr(6, 100) == std2::string_view("world"));   // clipped
  CHECK(v.substr(0) == v);
  CHECK(v.substr(0, 0).empty());
  CHECK(v.substr(11).empty());                              // at the end
  CHECK(v.substr(11, 5).empty());
  CHECK(v.substr(3, 0).empty());
  CHECK(std2::string_view("").substr(0).empty());
  // The result is a view into the same text.
  unsafe { CHECK(v.substr(6).data() == v.data() + 6); }
  // Nested cuts.
  CHECK(v.substr(2, 7).substr(2, 3) == std2::string_view("o w"));
}

void substr_multibyte() safe {
  // 'a' at 0, two bytes at 1, three at 3, 'b' at 6.
  std2::string_view v = "aé€b";
  CHECK(v.substr(1, 2) == std2::string_view("é"));
  CHECK(v.substr(3, 3) == std2::string_view("€"));
  CHECK(v.substr(1, 5) == std2::string_view("é€"));
  CHECK(v.substr(6) == std2::string_view("b"));
  std2::u16string_view w = u"a\U0001f600b";
  CHECK(w.substr(1, 2) == std2::u16string_view(u"\U0001f600"));
  CHECK(w.substr(3) == std2::u16string_view(u"b"));
  std2::u32string_view u = U"a\U0001f600b";
  CHECK(u.substr(1, 1) == std2::u32string_view(U"\U0001f600"));
}

void trim() safe {
  std2::string_view v = " \t\n\v\f\r text here \r\n";
  CHECK(v.trim() == std2::string_view("text here"));
  CHECK(v.trim_start() == std2::string_view("text here \r\n"));
  CHECK(v.trim_end() == std2::string_view(" \t\n\v\f\r text here"));
  CHECK(std2::string_view("none").trim() == std2::string_view("none"));
  CHECK(std2::string_view("none").trim_start() == std2::string_view("none"));
  CHECK(std2::string_view("none").trim_end() == std2::string_view("none"));
  CHECK(std2::string_view("   ").trim().empty());
  CHECK(std2::string_view("   ").trim_start().empty());
  CHECK(std2::string_view("   ").trim_end().empty());
  CHECK(std2::string_view("").trim().empty());
  CHECK(std2::string_view(" a ").trim() == std2::string_view("a"));
  CHECK(std2::string_view("a b").trim() == std2::string_view("a b"));
  // Only ASCII white space is removed: a no-break space stays, and so do
  // the bytes of a multi-byte character.
  CHECK(std2::string_view("  x ").trim() == std2::string_view(" x"));
  CHECK(std2::string_view(" é ").trim() == std2::string_view("é"));
  // Other control characters are not white space.
  CHECK(std2::string_view("\x01 a").trim().size() == 3u);
  CHECK(std2::string_view("\x0e").trim().size() == 1u);
  CHECK(std2::u16string_view(u" \t x \n").trim() == std2::u16string_view(u"x"));
  CHECK(std2::u32string_view(U" x ").trim_start() == std2::u32string_view(U"x "));
  CHECK(std2::u32string_view(U" x ").trim_end() == std2::u32string_view(U" x"));
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(find_text);
ALSO_CONSTANT(find_empty_needle);
ALSO_CONSTANT(find_overlapping);
ALSO_CONSTANT(find_multibyte);
ALSO_CONSTANT(find_unit);
ALSO_CONSTANT(rfind);
ALSO_CONSTANT(contains);
ALSO_CONSTANT(starts_with);
ALSO_CONSTANT(ends_with);
ALSO_CONSTANT(first_and_last_of);
ALSO_CONSTANT(substr);

int main() safe {
  find_text();
  find_empty_needle();
  find_overlapping();
  find_multibyte();
  find_unit();
  rfind();
  contains();
  starts_with();
  ends_with();
  first_and_last_of();
  substr();
  substr_multibyte();
  trim();
  return 0;
}
