// std2::hash: defined for integers, bool, character types, enumerations,
// std2 strings and string views, and specializable for a program's own
// types. Equal keys hash equally, a string and a view of the same text hash
// equally, and nearby keys spread over a table.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

enum class color : unsigned char { red, green, blue };
enum plain { one = 1, two = 2 };

struct point {
  int x;
  int y;
  bool operator==(self const^, point const^ rhs) safe { return self->x == rhs->x && self->y == rhs->y; }
};

template<>
struct std2::hash<point> {
  std::size_t operator()(self, const point^ p) noexcept safe {
    return std2::hash<long>()((long)p->x * 1000003 + p->y);
  }
};

template<class T>
std::size_t h(T value) safe {
  return std2::hash<T>()(value);
}

template<class T>
void equal_keys_differ_keys(T a, T b) safe {
  CHECK_EQ(h<T>(a), h<T>(a));
  CHECK(h<T>(a) != h<T>(b));
}

void integers() safe {
  equal_keys_differ_keys<signed char>(1, 2);
  equal_keys_differ_keys<unsigned char>(1, 2);
  equal_keys_differ_keys<short>(1, 2);
  equal_keys_differ_keys<unsigned short>(1, 2);
  equal_keys_differ_keys<int>(1, 2);
  equal_keys_differ_keys<unsigned>(1, 2);
  equal_keys_differ_keys<long>(1, 2);
  equal_keys_differ_keys<unsigned long>(1, 2);
  equal_keys_differ_keys<long long>(1, 2);
  equal_keys_differ_keys<unsigned long long>(1, 2);
  equal_keys_differ_keys<int>(0, -1);
  equal_keys_differ_keys<long long>(-9223372036854775807LL - 1, 9223372036854775807LL);
  equal_keys_differ_keys<unsigned long long>(0, 18446744073709551615ULL);
}

void bool_and_characters() safe {
  equal_keys_differ_keys<bool>(false, true);
  equal_keys_differ_keys<char>('a', 'b');
  equal_keys_differ_keys<wchar_t>(L'a', L'b');
  equal_keys_differ_keys<char8_t>(u8'a', u8'b');
  equal_keys_differ_keys<char16_t>(u'a', u'b');
  equal_keys_differ_keys<char32_t>(U'a', U'b');
}

void enumerations() safe {
  equal_keys_differ_keys<color>(color::red, color::blue);
  equal_keys_differ_keys<plain>(one, two);
}

void strings() safe {
  std2::string a("key");
  std2::string b("key");
  std2::string c("kez");
  std2::string empty{};
  std2::hash<std2::string> hs{};
  CHECK_EQ(hs(a), hs(b));
  CHECK(hs(a) != hs(c));
  CHECK(hs(a) != hs(empty));
  CHECK_EQ(hs(empty), hs(std2::string()));
  // A view hashes like the string it views.
  std2::hash<std2::string_view> hv{};
  std2::string_view av = a;
  std2::string_view lit = "key";
  CHECK_EQ(hv(av), hs(a));
  CHECK_EQ(hv(lit), hs(a));
  // The order of the characters matters.
  std2::string_view ab = "ab";
  std2::string_view ba = "ba";
  CHECK(hv(ab) != hv(ba));
  // A prefix differs from the whole.
  CHECK(hv(ab) != hv(ab.substr(0, 1)));
}

void wide_strings() safe {
  std2::u16string a(u"key");
  std2::u16string b(u"kez");
  std2::hash<std2::u16string> h16{};
  CHECK_EQ(h16(a), h16(a));
  CHECK(h16(a) != h16(b));
  std2::u32string c(U"key");
  std2::hash<std2::u32string> h32{};
  std2::hash<std2::u32string_view> h32v{};
  CHECK_EQ(h32(c), h32v(c.str()));
}

void user_type() safe {
  point p{1, 2};
  point q{1, 2};
  point r{2, 1};
  std2::hash<point> hp{};
  CHECK_EQ(hp(p), hp(q));
  CHECK(hp(p) != hp(r));
}

// Consecutive integers, which a table takes modulo its size, don't pile up:
// 1,000 of them over 64 positions leave none empty and none far above the
// mean of about 16.
void spread() safe {
  std2::vector<int> counts{};
  mut counts.resize(64, 0);
  for (int i = 0; i < 1000; ++i) {
    std::size_t at = std2::hash<int>()(i) % 64;
    mut counts[at] += 1;
  }
  int least = 1000;
  int most = 0;
  for (std::size_t i = 0; i < 64; ++i) {
    least = std2::min(least, counts[i]);
    most = std2::max(most, counts[i]);
  }
  CHECK(least > 0);
  CHECK(most < 48);
}

int main() safe {
  integers();
  bool_and_characters();
  enumerations();
  strings();
  wide_strings();
  user_type();
  spread();
  return 0;
}
