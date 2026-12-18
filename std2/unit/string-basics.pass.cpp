// std2::basic_string: construction (default, literal, view, slice, copy, s2
// literals), slice, str, conversion to a view, compare, ==, !=, <, data,
// size, capacity, empty, reserve and operator+.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using namespace std2::literals::string_literals;

std::size_t length(std2::string_view v) safe { return v.size(); }

void default_constructed() safe {
  std2::string s{};
  CHECK_EQ(s.size(), 0u);
  CHECK_EQ(s.capacity(), 0u);
  CHECK(s.empty());
  CHECK(s.str().empty());
  CHECK_EQ((*s.slice())~length, 0u);
  CHECK(s == std2::string_view(""));
  std2::u16string w{};
  CHECK(w.empty());
  std2::u32string u{};
  CHECK(u.empty());
  std2::wstring l{};
  CHECK(l.empty());
  std2::u8string e{};
  CHECK(e.empty());
}

void from_literal() safe {
  std2::string s("hello");
  CHECK_EQ(s.size(), 5u);
  CHECK(s.capacity() >= 5u);
  CHECK(!s.empty());
  CHECK(s == std2::string_view("hello"));
  unsafe { CHECK_EQ(s.data()[0], 'h'); }
  std2::string e("");
  CHECK(e.empty());
  CHECK_EQ(e.capacity(), 0u);
  std2::u16string w(u"\U0001f600");
  CHECK_EQ(w.size(), 2u);
  std2::u32string u(U"\U0001f600");
  CHECK_EQ(u.size(), 1u);
}

void from_view() safe {
  std2::string_view v = "some text";
  std2::string s(v.substr(5));
  CHECK(s == std2::string_view("text"));
  // The string owns a copy: its storage is not the view's.
  unsafe { CHECK(s.data() != v.data() + 5); }
  std2::string e(v.substr(0, 0));
  CHECK(e.empty());
}

void from_slice() safe {
  std2::vector<char> bytes{};
  mut bytes.push_back('o');
  mut bytes.push_back('k');
  std2::string s(bytes.slice());
  CHECK(s == std2::string_view("ok"));
  std2::vector<char> none{};
  std2::string e(none.slice());
  CHECK(e.empty());
}

void copy() safe {
  std2::string a("original");
  std2::string b = cpy a;
  CHECK(a == b);
  unsafe { CHECK(a.data() != b.data()); }
  mut b += " changed";
  CHECK(a == std2::string_view("original"));
  CHECK(b == std2::string_view("original changed"));
  // A copy of an empty string allocates nothing.
  std2::string e{};
  std2::string f = cpy e;
  CHECK(f.empty());
  CHECK_EQ(f.capacity(), 0u);
  // A copy takes only the size, not the spare capacity.
  std2::string roomy{};
  mut roomy.reserve(100);
  mut roomy += "x";
  std2::string tight = cpy roomy;
  CHECK_EQ(tight.size(), 1u);
  CHECK(tight.capacity() < 100u);
}

void relocate() safe {
  std2::string a("moved");
  unsafe { const char* p = a.data(); }
  std2::string b = rel a;
  CHECK(b == std2::string_view("moved"));
  // Relocation moves the bytes of the object, so the storage is the same.
  unsafe { CHECK(b.data() == p); }
}

void literals() safe {
  std2::string a = "abc"s2;
  std2::u8string b = u8"abc"s2;
  std2::u16string c = u"abc"s2;
  std2::u32string d = U"abc"s2;
  std2::wstring e = L"abc"s2;
  CHECK_EQ(a.size(), 3u);
  CHECK_EQ(b.size(), 3u);
  CHECK_EQ(c.size(), 3u);
  CHECK_EQ(d.size(), 3u);
  CHECK_EQ(e.size(), 3u);
  CHECK(a == std2::string_view("abc"));
  CHECK(c.str() == std2::u16string_view(u"abc"));
  CHECK(""s2.empty());
}

void slice_and_str() safe {
  std2::string s("xyz");
  const [char; dyn]^ units = s.slice();
  CHECK_EQ((*units)~length, 3u);
  CHECK_EQ(units[2], 'z');
  std2::string_view v = s.str();
  CHECK_EQ(v.size(), 3u);
  unsafe { CHECK(v.data() == s.data()); }
  // The conversion to a view is implicit.
  CHECK_EQ(length(s), 3u);
  std2::string_view w = s;
  CHECK(w == v);
}

void compare() safe {
  std2::string a("abc");
  std2::string same("abc");
  std2::string more("abd");
  std2::string longer("abcd");
  std2::string empty{};
  CHECK_EQ(a.compare(same), 0);
  CHECK(a.compare(more) < 0);
  CHECK(more.compare(a) > 0);
  CHECK(a.compare(longer) < 0);
  CHECK(longer.compare(a) > 0);
  CHECK(a.compare(empty) > 0);
  CHECK(empty.compare(a) < 0);
  CHECK_EQ(empty.compare(empty), 0);
}

void equality() safe {
  std2::string a("abc");
  std2::string same("abc");
  std2::string other("abd");
  std2::string empty{};
  std2::string none("");
  CHECK(a == same);
  CHECK(!(a == other));
  CHECK(a != other);
  CHECK(!(a != same));
  CHECK(empty == none);
  CHECK(!(a == empty));
  // With a view on either side.
  CHECK(a == std2::string_view("abc"));
  CHECK(std2::string_view("abc") == a);
  CHECK(a != std2::string_view("ab"));
  CHECK(std2::string_view("ab") != a);
}

void less() safe {
  std2::string a("a");
  std2::string b("b");
  std2::string ab("ab");
  std2::string empty{};
  CHECK(a < b);
  CHECK(!(b < a));
  CHECK(!(a < a));
  CHECK(a < ab);
  CHECK(empty < a);
  CHECK(!(a < empty));
}

void reserve() safe {
  std2::string s{};
  mut s.reserve(0);
  CHECK_EQ(s.capacity(), 0u);
  mut s.reserve(10);
  CHECK(s.capacity() >= 10u);
  CHECK(s.empty());
  std::size_t cap = s.capacity();
  unsafe { const char* p = s.data(); }
  mut s += "0123456789";
  // Filling the reserved room doesn't reallocate.
  CHECK_EQ(s.capacity(), cap);
  unsafe { CHECK(s.data() == p); }
  // A smaller request changes nothing.
  mut s.reserve(5);
  CHECK_EQ(s.capacity(), cap);
  // A larger one keeps the text.
  mut s.reserve(1000);
  CHECK(s.capacity() >= 1000u);
  CHECK(s == std2::string_view("0123456789"));
  std2::u32string w{};
  mut w.reserve(8);
  CHECK(w.capacity() >= 8u);
}

void plus() safe {
  std2::string a("left");
  std2::string sum = a + " right";
  CHECK(sum == std2::string_view("left right"));
  CHECK(a == std2::string_view("left"));
  std2::string b("!");
  std2::string three = a + b.str();
  CHECK(three == std2::string_view("left!"));
  std2::string empty{};
  CHECK((empty + "") == std2::string_view(""));
  CHECK((empty + "x") == std2::string_view("x"));
  CHECK((a + "") == a);
  std2::u16string w(u"a");
  CHECK((w + u"\U0001f600").size() == 3u);
}

int main() safe {
  default_constructed();
  from_literal();
  from_view();
  from_slice();
  copy();
  relocate();
  literals();
  slice_and_str();
  compare();
  equality();
  less();
  reserve();
  plus();
  return 0;
}
