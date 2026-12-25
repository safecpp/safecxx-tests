// std2::basic_string assign, '=' and '==' with a literal, resize and
// shrink_to_fit; std2::basic_string_view remove_prefix and remove_suffix.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t

#include "Inputs/check.h"

#feature on safety

using std2::string;
using std2::string_view;

void assignment() safe {
  string s("some text that is long enough");
  std::size_t room = s.capacity();
  mut s = "short";
  CHECK(s == "short");
  CHECK("short" == s);
  CHECK(s != "shorter" && s != "" && "" != s);
  CHECK(s == string_view("short") && string_view("short") == s);
  CHECK_EQ(s.capacity(), room);
  mut s.assign("");
  CHECK(s.empty() && s == "");
  string other("other");
  mut s = other.str();
  CHECK(s == other);
  // An owned string is relocated in.
  s = rel other;
  CHECK(s == "other");
  s = string("a third one, also long enough");
  CHECK_EQ(s.size(), 29u);
  std2::u16string w{};
  mut w = u"\u00e9";
  CHECK(w == u"\u00e9");
}

void resizing() safe {
  string s{};
  mut s.shrink_to_fit();
  mut s.resize(0);
  CHECK(s.empty());
  mut s.resize(3, 'x');
  CHECK(s == "xxx");
  mut s.resize(40, 'y');
  CHECK(s.size() == 40 && s.str().slice()[2] == 'x' && s.str().slice()[39] == 'y');
  mut s.resize(4);
  CHECK(s == "xxxy" && s.capacity() >= 40);
  mut s.shrink_to_fit();
  CHECK(s == "xxxy" && s.capacity() == 4);
  mut s.resize(5);
  CHECK(s.str().slice()[4] == '\0');
  mut s.clear();
  mut s.shrink_to_fit();
  CHECK_EQ(s.capacity(), 0u);
  mut s = "again";
  CHECK(s == "again");
  std2::u32string u{};
  mut u.resize(2, U'\U0001f600');
  CHECK(u == U"\U0001f600\U0001f600");
}

auto after/(a)(string_view/a v) safe -> string_view/a {
  mut v.remove_prefix(2);
  return v;
}

void views() safe {
  string owner("h\u00e9llo");
  string_view v = owner.str();
  mut v.remove_prefix(1);
  CHECK(v == string_view("\u00e9llo"));
  mut v.remove_suffix(2);
  CHECK(v == string_view("\u00e9l"));
  mut v.remove_prefix(3);
  CHECK(v.empty());
  mut v.remove_prefix(0);
  mut v.remove_suffix(0);
  CHECK(owner == "h\u00e9llo");
  CHECK(after("abcd") == string_view("cd"));
}

int main() safe {
  assignment();
  resizing();
  views();
}
