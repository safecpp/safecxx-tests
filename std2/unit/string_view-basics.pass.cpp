// std2::basic_string_view: construction (literal, slice, sv2 literals of the
// five character types), data, size, empty, ==, !=, compare, <, slice,
// is_char_boundary, is_valid_utf and checked_string_view; string_constant.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using namespace std2::literals::string_literals;

// The bytes given, up to the first negative one.
std2::vector<char> bytes(int a, int b = -1, int c = -1, int d = -1, int e = -1) safe {
  std2::vector<char> v{};
  int all[5] = { a, b, c, d, e };
  for (int i = 0; i < 5; ++i) {
    if (all[i] < 0) break;
    mut v.push_back(static_cast<char>(all[i]));
  }
  return rel v;
}

bool valid8(int a, int b = -1, int c = -1, int d = -1, int e = -1) safe {
  std2::vector<char> v = bytes(a, b, c, d, e);
  return std2::string_view::is_valid_utf(v.slice());
}

constexpr void string_constant() safe {
  std2::string_constant<char> c = "abc";
  const [char; dyn]^/static text = c.text();
  CHECK_EQ((*text)~length, 3u);
  CHECK_EQ(text[0], 'a');
  CHECK_EQ(text[2], 'c');
  std2::string_constant<char> empty = "";
  CHECK_EQ((*empty.text())~length, 0u);
}

constexpr void from_literal() safe {
  std2::string_view v = "hello";
  CHECK_EQ(v.size(), 5u);
  CHECK(!v.empty());
  unsafe { CHECK_EQ(v.data()[0], 'h'); }
  unsafe { CHECK_EQ(v.data()[4], 'o'); }
  std2::string_view e = "";
  CHECK_EQ(e.size(), 0u);
  CHECK(e.empty());
}

void from_slice() safe {
  std2::vector<char> v = bytes('o', 'k');
  std2::string_view s(v.slice());
  CHECK_EQ(s.size(), 2u);
  CHECK(s == std2::string_view("ok"));
  std2::vector<char> none{};
  std2::string_view e(none.slice());
  CHECK(e.empty());
  // Multi-byte text is accepted whole.
  std2::vector<char> euro = bytes(0xe2, 0x82, 0xac);
  std2::string_view es(euro.slice());
  CHECK_EQ(es.size(), 3u);
}

void literals() safe {
  auto a = "abc"sv2;
  auto b = u8"abc"sv2;
  auto c = u"abc"sv2;
  auto d = U"abc"sv2;
  auto e = L"abc"sv2;
  CHECK_EQ(a.size(), 3u);
  CHECK_EQ(b.size(), 3u);
  CHECK_EQ(c.size(), 3u);
  CHECK_EQ(d.size(), 3u);
  CHECK_EQ(e.size(), 3u);
  CHECK(a == std2::string_view("abc"));
  CHECK(b == std2::u8string_view(u8"abc"));
  CHECK(c == std2::u16string_view(u"abc"));
  CHECK(d == std2::u32string_view(U"abc"));
  CHECK(e == std2::wstring_view(L"abc"));
  // Text outside ASCII, in each encoding.
  CHECK_EQ("€"sv2.size(), 3u);
  CHECK_EQ(u8"€"sv2.size(), 3u);
  CHECK_EQ(u"€"sv2.size(), 1u);
  CHECK_EQ(u"\U0001f600"sv2.size(), 2u);
  CHECK_EQ(U"\U0001f600"sv2.size(), 1u);
  CHECK_EQ(L"\U0001f600"sv2.size(), sizeof(wchar_t) == 2 ? 2u : 1u);
  CHECK_EQ(""sv2.size(), 0u);
}

void equality() safe {
  std2::string_view a = "same";
  std2::string_view b = "same";
  std2::string_view c = "sama";
  std2::string_view d = "sam";
  std2::string_view e = "";
  CHECK(a == b);
  CHECK(!(a == c));
  CHECK(!(a == d));
  CHECK(!(a == e));
  CHECK(e == std2::string_view(""));
  CHECK(a != c);
  CHECK(!(a != b));
  // An empty view of a slice with no storage equals an empty literal.
  std2::vector<char> none{};
  std2::string_view n(none.slice());
  CHECK(n == e);
  CHECK(e == n);
  // Wide units compare whole units.
  std2::u32string_view w = U"a\U0001f600";
  CHECK(w == std2::u32string_view(U"a\U0001f600"));
  CHECK(!(w == std2::u32string_view(U"a\U0001f601")));
}

constexpr void compare() safe {
  std2::string_view a = "abc";
  CHECK_EQ(a.compare("abc"), 0);
  CHECK(a.compare("abd") < 0);
  CHECK(a.compare("abb") > 0);
  CHECK(a.compare("ab") > 0);
  CHECK(a.compare("abcd") < 0);
  CHECK(a.compare("") > 0);
  CHECK_EQ(std2::string_view("").compare(""), 0);
  CHECK(std2::string_view("").compare("a") < 0);
  // Units compare as unsigned: a byte above 0x7f orders after ASCII.
  CHECK(std2::string_view("é").compare("z") > 0);
  CHECK(std2::string_view("z").compare("é") < 0);
  CHECK(std2::u16string_view(u"￿").compare(u"a") > 0);
}

constexpr void less() safe {
  CHECK(std2::string_view("a") < std2::string_view("b"));
  CHECK(!(std2::string_view("b") < std2::string_view("a")));
  CHECK(!(std2::string_view("a") < std2::string_view("a")));
  CHECK(std2::string_view("") < std2::string_view("a"));
  CHECK(std2::string_view("ab") < std2::string_view("abc"));
  CHECK(std2::string_view("z") < std2::string_view("é"));
}

constexpr void slice() safe {
  std2::string_view v = "xyz";
  const [char; dyn]^ s = v.slice();
  CHECK_EQ((*s)~length, 3u);
  CHECK_EQ(s[1], 'y');
  CHECK_EQ((*std2::string_view("").slice())~length, 0u);
}

constexpr void char_boundary_utf8() safe {
  // 'a', two bytes, three bytes, four bytes: boundaries at 0 1 3 6 10.
  std2::string_view v = "aé€\U0001f600";
  CHECK_EQ(v.size(), 10u);
  bool want[12] = { true, true, false, true, false, false, true, false, false, false, true, false };
  for (std::size_t i = 0; i < 12; ++i)
    CHECK_EQ(v.is_char_boundary(i), want[i]);
  CHECK(std2::string_view("").is_char_boundary(0));
  CHECK(!std2::string_view("").is_char_boundary(1));
}

constexpr void char_boundary_wide() safe {
  // A surrogate pair is one character of two units.
  std2::u16string_view v = u"a\U0001f600b";
  CHECK_EQ(v.size(), 4u);
  CHECK(v.is_char_boundary(0));
  CHECK(v.is_char_boundary(1));
  CHECK(!v.is_char_boundary(2));
  CHECK(v.is_char_boundary(3));
  CHECK(v.is_char_boundary(4));
  CHECK(!v.is_char_boundary(5));
  // Every position of UTF-32 is a boundary.
  std2::u32string_view w = U"a\U0001f600b";
  for (std::size_t i = 0; i <= 3; ++i)
    CHECK(w.is_char_boundary(i));
  CHECK(!w.is_char_boundary(4));
  std2::wstring_view l = L"ab";
  CHECK(l.is_char_boundary(1));
  CHECK(l.is_char_boundary(2));
  CHECK(!l.is_char_boundary(3));
}

void valid_utf8() safe {
  CHECK(valid8('a'));
  CHECK(valid8('a', 'b', 'c'));
  CHECK(valid8(0x7f));
  CHECK(valid8(0xc3, 0xa9));                // U+00E9
  CHECK(valid8(0xe2, 0x82, 0xac));          // U+20AC
  CHECK(valid8(0xf0, 0x9f, 0x98, 0x80));    // U+1F600
  CHECK(valid8('a', 0xc3, 0xa9, 'b'));
  std2::vector<char> none{};
  CHECK(std2::string_view::is_valid_utf(none.slice()));
}

void invalid_utf8() safe {
  // A continuation byte with nothing before it.
  CHECK(!valid8(0x80));
  CHECK(!valid8(0xbf));
  CHECK(!valid8('a', 0x80));
  // Sequences cut short, at the end and before another character.
  CHECK(!valid8(0xc3));
  CHECK(!valid8(0xe2));
  CHECK(!valid8(0xe2, 0x82));
  CHECK(!valid8(0xf0));
  CHECK(!valid8(0xf0, 0x9f));
  CHECK(!valid8(0xf0, 0x9f, 0x98));
  CHECK(!valid8(0xc3, 'a'));
  CHECK(!valid8(0xe2, 0x82, 'a'));
  CHECK(!valid8(0xe2, 'a', 0xac));
  CHECK(!valid8(0xf0, 0x9f, 0x98, 'a'));
  CHECK(!valid8(0xf0, 0x9f, 'a', 0x80));
  CHECK(!valid8(0xf0, 'a', 0x98, 0x80));
  // Bytes that never appear in UTF-8.
  CHECK(!valid8(0xf8, 0x80, 0x80, 0x80, 0x80));
  CHECK(!valid8(0xfe));
  CHECK(!valid8(0xff));
  // A valid character followed by a bad byte.
  CHECK(!valid8(0xc3, 0xa9, 0xff));
}

void valid_utf_wide() safe {
  std2::vector<char8_t> u8{};
  mut u8.push_back(char8_t(0xe2));
  mut u8.push_back(char8_t(0x82));
  CHECK(!std2::u8string_view::is_valid_utf(u8.slice()));
  mut u8.push_back(char8_t(0xac));
  CHECK(std2::u8string_view::is_valid_utf(u8.slice()));

  std2::vector<char16_t> u16{};
  mut u16.push_back(u'a');
  mut u16.push_back(char16_t(0xffff));
  CHECK(std2::u16string_view::is_valid_utf(u16.slice()));
  mut u16.push_back(char16_t(0xd83d));    // a high surrogate at the end
  CHECK(!std2::u16string_view::is_valid_utf(u16.slice()));
  mut u16.push_back(char16_t(0xde00));    // its low surrogate
  CHECK(std2::u16string_view::is_valid_utf(u16.slice()));
  mut u16.push_back(char16_t(0xde00));    // a low surrogate alone
  CHECK(!std2::u16string_view::is_valid_utf(u16.slice()));
  std2::vector<char16_t> pair{};
  mut pair.push_back(char16_t(0xd83d));   // high followed by a non-surrogate
  mut pair.push_back(u'a');
  CHECK(!std2::u16string_view::is_valid_utf(pair.slice()));

  std2::vector<char32_t> u32{};
  mut u32.push_back(U'a');
  mut u32.push_back(char32_t(0xd7ff));
  mut u32.push_back(char32_t(0xe000));
  mut u32.push_back(char32_t(0x10ffff));
  CHECK(std2::u32string_view::is_valid_utf(u32.slice()));
  std2::vector<char32_t> surrogate{};
  mut surrogate.push_back(char32_t(0xd800));
  CHECK(!std2::u32string_view::is_valid_utf(surrogate.slice()));
  std2::vector<char32_t> low{};
  mut low.push_back(char32_t(0xdfff));
  CHECK(!std2::u32string_view::is_valid_utf(low.slice()));
  std2::vector<char32_t> beyond{};
  mut beyond.push_back(char32_t(0x110000));
  CHECK(!std2::u32string_view::is_valid_utf(beyond.slice()));

  std2::vector<wchar_t> w{};
  mut w.push_back(L'a');
  CHECK(std2::wstring_view::is_valid_utf(w.slice()));
  mut w.push_back(wchar_t(0xdc00));
  CHECK(!std2::wstring_view::is_valid_utf(w.slice()));
}

void checked_view() safe {
  std2::vector<char> good = bytes('o', 'k', 0xc3, 0xa9);
  auto v = std2::checked_string_view(good.slice());
  CHECK(v.is_some());
  CHECK((rel v).or_panic() == std2::string_view("oké"));
  std2::vector<char> bad = bytes('o', 'k', 0xc3);
  CHECK(std2::checked_string_view(bad.slice()).is_none());
  std2::vector<char> none{};
  auto e = std2::checked_string_view(none.slice());
  CHECK(e.is_some());
  CHECK((rel e).or_panic().empty());
  std2::vector<char16_t> u16{};
  mut u16.push_back(char16_t(0xdc00));
  CHECK(std2::checked_string_view(u16.slice()).is_none());
  std2::vector<char32_t> u32{};
  mut u32.push_back(U'x');
  CHECK(std2::checked_string_view(u32.slice()).is_some());
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(string_constant);
ALSO_CONSTANT(from_literal);
ALSO_CONSTANT(compare);
ALSO_CONSTANT(less);
ALSO_CONSTANT(slice);
ALSO_CONSTANT(char_boundary_utf8);
ALSO_CONSTANT(char_boundary_wide);

int main() safe {
  string_constant();
  from_literal();
  from_slice();
  literals();
  equality();
  compare();
  less();
  slice();
  char_boundary_utf8();
  char_boundary_wide();
  valid_utf8();
  invalid_utf8();
  valid_utf_wide();
  checked_view();
  return 0;
}
