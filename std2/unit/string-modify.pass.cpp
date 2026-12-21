// std2::basic_string editing: append, +=, push, clear, insert, erase,
// replace, pop_back, to_upper, to_lower, growth of the capacity, and the
// searches and cuts it shares with string_view.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

constexpr std::size_t npos = std2::string::npos;

void append() safe {
  std2::string s{};
  mut s.append("");
  CHECK(s.empty());
  CHECK_EQ(s.capacity(), 0u);     // appending nothing allocates nothing
  mut s.append("ab");
  mut s.append("cd");
  mut s.append("");
  CHECK(s == std2::string_view("abcd"));
  mut s += "ef";
  CHECK(s == std2::string_view("abcdef"));
  // A view of another string.
  std2::string other("é!");
  mut s += other.str();
  CHECK(s == std2::string_view("abcdefé!"));
  // A copy of the string's own text.
  std2::string self_copy = cpy s;
  mut s += self_copy.str();
  CHECK_EQ(s.size(), 18u);
  std2::u16string w(u"a");
  mut w.append(u"\U0001f600");
  mut w += u"b";
  CHECK(w.str() == std2::u16string_view(u"a\U0001f600b"));
  std2::u32string u{};
  mut u += U"xy";
  CHECK_EQ(u.size(), 2u);
}

// Appending one unit at a time reallocates a logarithmic number of times.
void growth() safe {
  std2::string s{};
  int reallocations = 0;
  std::size_t cap = 0;
  for (int i = 0; i < 10000; ++i) {
    mut s += "x";
    CHECK(s.capacity() >= s.size());
    if (s.capacity() != cap) {
      ++reallocations;
      cap = s.capacity();
    }
  }
  CHECK_EQ(s.size(), 10000u);
  CHECK(reallocations <= 20);
  for (std::size_t i = 0; i < s.size(); ++i)
    CHECK_EQ(s.slice()[i], 'x');
}

void push() safe {
  std2::string s{};
  mut s.push(U'a');
  CHECK_EQ(s.size(), 1u);
  mut s.push(char32_t(0x7f));
  CHECK_EQ(s.size(), 2u);
  mut s.push(char32_t(0x80));
  CHECK_EQ(s.size(), 4u);
  mut s.push(char32_t(0x7ff));
  CHECK_EQ(s.size(), 6u);
  mut s.push(char32_t(0x800));
  CHECK_EQ(s.size(), 9u);
  mut s.push(char32_t(0xd7ff));
  mut s.push(char32_t(0xe000));
  mut s.push(char32_t(0xffff));
  CHECK_EQ(s.size(), 18u);
  mut s.push(char32_t(0x10000));
  CHECK_EQ(s.size(), 22u);
  mut s.push(char32_t(0x10ffff));
  CHECK_EQ(s.size(), 26u);
  CHECK(s == std2::string_view("a\u007f\u0080߿ࠀ퟿￿\U00010000\U0010ffff"));
  CHECK(std2::string_view::is_valid_utf(s.slice()));
  // What was pushed is what chars() reads back.
  auto it = s.str().chars();
  char32_t want[10] = { U'a', 0x7f, 0x80, 0x7ff, 0x800, 0xd7ff, 0xe000, 0xffff, 0x10000, 0x10ffff };
  for (int i = 0; i < 10; ++i)
    CHECK_EQ(mut it.next().or_panic(), want[i]);
  CHECK(mut it.next().is_none());
  std2::u8string e{};
  mut e.push(char32_t(0x20ac));
  CHECK_EQ(e.size(), 3u);
}

void clear() safe {
  std2::string s("some text");
  std::size_t cap = s.capacity();
  mut s.clear();
  CHECK(s.empty());
  CHECK_EQ(s.capacity(), cap);
  mut s.clear();
  CHECK(s.empty());
  mut s += "again";
  CHECK(s == std2::string_view("again"));
  std2::string never{};
  mut never.clear();
  CHECK(never.empty());
}

void insert() safe {
  std2::string s("hello world");
  mut s.insert(5, ",");
  CHECK(s == std2::string_view("hello, world"));
  mut s.insert(0, ">> ");
  CHECK(s == std2::string_view(">> hello, world"));
  mut s.insert(s.size(), "!");
  CHECK(s == std2::string_view(">> hello, world!"));
  mut s.insert(3, "");
  CHECK(s == std2::string_view(">> hello, world!"));
  // Into an empty string, with and without capacity.
  std2::string e{};
  mut e.insert(0, "");
  CHECK(e.empty());
  mut e.insert(0, "first");
  CHECK(e == std2::string_view("first"));
  std2::string r{};
  mut r.reserve(32);
  mut r.insert(0, "x");
  mut r.insert(0, "y");
  CHECK(r == std2::string_view("yx"));
  // Many inserts at the front, forcing reallocation with a tail to move.
  std2::string front("z");
  for (int i = 0; i < 100; ++i) mut front.insert(0, "ab");
  CHECK_EQ(front.size(), 201u);
  CHECK(front.ends_with("abz"));
  CHECK(front.starts_with("abab"));
}

void insert_multibyte() safe {
  // Positions 0, 1, 3 and 6 are boundaries of "a" "é" "€".
  std2::string s("aé€");
  mut s.insert(1, "\U0001f600");
  CHECK(s == std2::string_view("a\U0001f600é€"));
  mut s.insert(7, "-");
  CHECK(s == std2::string_view("a\U0001f600é-€"));
  CHECK(std2::string_view::is_valid_utf(s.slice()));
  std2::u16string w(u"a\U0001f600b");
  mut w.insert(1, u"-");
  mut w.insert(4, u"+");
  CHECK(w.str() == std2::u16string_view(u"a-\U0001f600+b"));
  std2::u32string u(U"ab");
  mut u.insert(1, U"\U0001f600");
  CHECK(u.str() == std2::u32string_view(U"a\U0001f600b"));
}

void erase() safe {
  std2::string s("hello, world!");
  mut s.erase(5, 1);
  CHECK(s == std2::string_view("hello world!"));
  mut s.erase(0, 6);
  CHECK(s == std2::string_view("world!"));
  mut s.erase(5);
  CHECK(s == std2::string_view("world"));
  mut s.erase(2, 0);
  CHECK(s == std2::string_view("world"));
  mut s.erase(5);               // at the end: nothing to remove
  CHECK(s == std2::string_view("world"));
  mut s.erase(1, 100);          // clipped to the end
  CHECK(s == std2::string_view("w"));
  mut s.erase(0);
  CHECK(s.empty());
  mut s.erase(0);
  mut s.erase(0, 5);
  CHECK(s.empty());
  std2::string never{};
  mut never.erase(0);
  CHECK(never.empty());
}

void erase_multibyte() safe {
  std2::string s("aé€b");
  mut s.erase(1, 2);
  CHECK(s == std2::string_view("a€b"));
  mut s.erase(1, 3);
  CHECK(s == std2::string_view("ab"));
  std2::u16string w(u"a\U0001f600b");
  mut w.erase(1, 2);
  CHECK(w.str() == std2::u16string_view(u"ab"));
  std2::u32string u(U"a\U0001f600b");
  mut u.erase(1, 1);
  CHECK(u.str() == std2::u32string_view(U"ab"));
}

void replace() safe {
  std2::string s("hello world");
  mut s.replace(0, 5, "goodbye");        // longer
  CHECK(s == std2::string_view("goodbye world"));
  mut s.replace(8, 5, "all");            // shorter
  CHECK(s == std2::string_view("goodbye all"));
  mut s.replace(0, 7, "welcome");        // the same length
  CHECK(s == std2::string_view("welcome all"));
  mut s.replace(7, 0, ",");              // an insertion
  CHECK(s == std2::string_view("welcome, all"));
  mut s.replace(7, 1, "");               // a removal
  CHECK(s == std2::string_view("welcome all"));
  mut s.replace(8, 100, "home");         // clipped to the end
  CHECK(s == std2::string_view("welcome home"));
  mut s.replace(s.size(), 0, "!");       // at the end
  CHECK(s == std2::string_view("welcome home!"));
  mut s.replace(0, s.size(), "");
  CHECK(s.empty());
  mut s.replace(0, 0, "new");
  CHECK(s == std2::string_view("new"));
  std2::string m("aéb");
  mut m.replace(1, 2, "€");
  CHECK(m == std2::string_view("a€b"));
}

void pop_back() safe {
  std2::string s("aé€\U0001f600");
  CHECK_EQ(s.size(), 10u);
  CHECK_EQ(mut s.pop_back().or_panic(), char32_t(0x1f600));
  CHECK_EQ(s.size(), 6u);
  CHECK_EQ(mut s.pop_back().or_panic(), char32_t(0x20ac));
  CHECK_EQ(s.size(), 3u);
  CHECK_EQ(mut s.pop_back().or_panic(), char32_t(0xe9));
  CHECK_EQ(s.size(), 1u);
  CHECK_EQ(mut s.pop_back().or_panic(), U'a');
  CHECK(s.empty());
  CHECK(mut s.pop_back().is_none());
  CHECK(mut s.pop_back().is_none());
  std2::string never{};
  CHECK(mut never.pop_back().is_none());
  std2::u16string w(u"a\U0001f600");
  CHECK_EQ(mut w.pop_back().or_panic(), char32_t(0x1f600));
  CHECK_EQ(w.size(), 1u);
  CHECK_EQ(mut w.pop_back().or_panic(), U'a');
  CHECK(mut w.pop_back().is_none());
  std2::u32string u(U"a\U0001f600");
  CHECK_EQ(mut u.pop_back().or_panic(), char32_t(0x1f600));
  CHECK_EQ(u.size(), 1u);
}

void case_conversion() safe {
  std2::string s("Hello, World! 123 az AZ");
  std2::string up = s.to_upper();
  std2::string low = s.to_lower();
  CHECK(up == std2::string_view("HELLO, WORLD! 123 AZ AZ"));
  CHECK(low == std2::string_view("hello, world! 123 az az"));
  CHECK(s == std2::string_view("Hello, World! 123 az AZ"));   // unchanged
  // The characters next to the letters in ASCII are left alone.
  std2::string edges("@[`{");
  CHECK(edges.to_upper() == edges);
  CHECK(edges.to_lower() == edges);
  // Only ASCII letters change.
  std2::string accented("éÉx");
  CHECK(accented.to_upper() == std2::string_view("éÉX"));
  CHECK(accented.to_lower() == std2::string_view("éÉx"));
  std2::string empty{};
  CHECK(empty.to_upper().empty());
  CHECK(empty.to_lower().empty());
  std2::u16string w(u"aBé");
  CHECK(w.to_upper().str() == std2::u16string_view(u"ABé"));
  CHECK(w.to_lower().str() == std2::u16string_view(u"abé"));
}

// The members a string forwards to its view.
void searches() safe {
  std2::string s("  one two one  ");
  CHECK_EQ(s.find("one"), 2u);
  CHECK_EQ(s.find("one", 3), 10u);
  CHECK_EQ(s.find("three"), npos);
  CHECK_EQ(s.find('t'), 6u);
  CHECK_EQ(s.find('t', 7), npos);
  CHECK_EQ(s.rfind("one"), 10u);
  CHECK(s.contains("two"));
  CHECK(!s.contains("owt"));
  CHECK(s.starts_with("  one"));
  CHECK(!s.starts_with("one"));
  CHECK(s.ends_with("one  "));
  CHECK(!s.ends_with("one"));
  CHECK_EQ(s.find_first_of("tw"), 6u);
  CHECK_EQ(s.find_first_of("tw", 7), 7u);
  CHECK_EQ(s.find_last_of("tw"), 7u);
  CHECK_EQ(s.find_first_of("xyz"), npos);
  CHECK(s.substr(2, 3) == std2::string_view("one"));
  CHECK(s.substr(10) == std2::string_view("one  "));
  CHECK(s.trim() == std2::string_view("one two one"));
  CHECK(s.trim_start() == std2::string_view("one two one  "));
  CHECK(s.trim_end() == std2::string_view("  one two one"));
  std2::string empty{};
  CHECK_EQ(empty.find("a"), npos);
  CHECK_EQ(empty.find(""), 0u);
  CHECK_EQ(empty.rfind(""), 0u);
  CHECK(empty.trim().empty());
  CHECK(empty.substr(0).empty());
  CHECK(empty.starts_with(""));
  CHECK(empty.ends_with(""));
  CHECK_EQ(empty.find('a'), npos);
  CHECK_EQ(empty.find_first_of("a"), npos);
  CHECK_EQ(empty.find_last_of("a"), npos);
}

// The iterators, over a string's text.
void iterate() safe {
  std2::string s("a=1\nb=2\n");
  auto lines = s.str().lines();
  int count = 0;
  for (;;) {
    auto line = mut lines.next();
    if (line.is_none()) break;
    auto parts = (rel line).or_panic().split("=");
    CHECK_EQ(mut parts.next().or_panic().size(), 1u);
    CHECK_EQ(mut parts.next().or_panic().size(), 1u);
    CHECK(mut parts.next().is_none());
    ++count;
  }
  CHECK_EQ(count, 2);
}

int main() safe {
  append();
  growth();
  push();
  clear();
  insert();
  insert_multibyte();
  erase();
  erase_multibyte();
  replace();
  pop_back();
  case_conversion();
  searches();
  iterate();
  return 0;
}
