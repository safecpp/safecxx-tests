// The iterator types of split, lines, chars, unordered_map and
// unordered_set implement std2::iterator, so a ranged-for takes them.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;

static_assert(impl<std2::basic_string_split<char>, std2::iterator>);
static_assert(impl<std2::basic_string_lines<char>, std2::iterator>);
static_assert(impl<std2::basic_string_chars<char>, std2::iterator>);
static_assert(impl<std2::unordered_map_iterator<int, int>, std2::iterator>);

// `mut` in the range asks for the mutable iterator, as ^ does.
void mut_range() safe {
  std2::vector<int> v{1, 2, 3};
  for (int^ x : mut v) *x += 1;
  for (int^ x : ^v) *x += 1;
  int sum = 0;
  for (const int^ x : v) sum += *x;
  CHECK_EQ(sum, 12);
}

int main() safe {
  mut_range();
  std2::vector<std2::string> pieces{};
  for (sv p : sv("a,b,,c").split(sv(",")))
    mut pieces.push_back(std2::string(p));
  CHECK_EQ(pieces.size(), 4u);
  CHECK(pieces[0].str() == sv("a"));
  CHECK(pieces[2].str() == sv(""));
  CHECK(pieces[3].str() == sv("c"));

  int lines = 0;
  for (sv l : sv("x\ny\r\nz").lines()) {
    CHECK_EQ(l.size(), 1u);
    ++lines;
  }
  CHECK_EQ(lines, 3);

  std2::vector<char32_t> chars{};
  for (char32_t c : sv("h\xc3\xa9!").chars())
    mut chars.push_back(c);
  CHECK_EQ(chars.size(), 3u);
  CHECK(chars[1] == U'\u00e9');

  std2::unordered_map<int, int> m{};
  for (int i = 1; i <= 20; ++i) mut m.insert(i, i * 10);
  int keys = 0, values = 0;
  for (const std2::map_entry<int, int>^ e : m.iter()) {
    keys += e->key;
    values += e->value;
  }
  CHECK_EQ(keys, 210);
  CHECK_EQ(values, 2100);

  std2::unordered_set<int> s{};
  for (int i = 1; i <= 20; ++i) mut s.insert(i);
  int sum = 0;
  for (const int^ k : s.iter()) sum += *k;
  CHECK_EQ(sum, 210);
  return 0;
}
