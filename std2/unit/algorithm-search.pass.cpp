// std2 algorithms that read or fill a slice: find, lower_bound,
// upper_bound, binary_search, min_element, max_element, fill and copy.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

long at(std2::optional<std::size_t> position) safe {
  return match(position) -> long { .some(i) => (long)i; .none => -1; };
}

void find() safe {
  std2::vector<int> v { 3, 1, 4, 1, 5 };
  int one = 1, three = 3, five = 5, nine = 9;
  CHECK_EQ(at(std2::find(v.slice(), three)), 0);      // the first element
  CHECK_EQ(at(std2::find(v.slice(), one)), 1);        // the first of two
  CHECK_EQ(at(std2::find(v.slice(), five)), 4);       // the last element
  CHECK_EQ(at(std2::find(v.slice(), nine)), -1);
  std2::vector<int> empty { };
  CHECK_EQ(at(std2::find(empty.slice(), one)), -1);
  CHECK_EQ(at(std2::find(std2::subslice(v.slice(), 2, 5), one)), 1);
  std2::vector<std2::string> words { };
  mut words.push_back(std2::string("a"));
  mut words.push_back(std2::string("b"));
  std2::string b("b");
  CHECK_EQ(at(std2::find(words.slice(), b)), 1);
}

void bounds() safe {
  std2::vector<int> v { 1, 3, 3, 3, 5, 7 };
  int zero = 0, one = 1, two = 2, three = 3, seven = 7, eight = 8;
  CHECK_EQ(std2::lower_bound(v.slice(), zero), 0u);
  CHECK_EQ(std2::upper_bound(v.slice(), zero), 0u);
  CHECK_EQ(std2::lower_bound(v.slice(), one), 0u);
  CHECK_EQ(std2::upper_bound(v.slice(), one), 1u);
  CHECK_EQ(std2::lower_bound(v.slice(), two), 1u);
  CHECK_EQ(std2::upper_bound(v.slice(), two), 1u);
  CHECK_EQ(std2::lower_bound(v.slice(), three), 1u);  // the start of the run
  CHECK_EQ(std2::upper_bound(v.slice(), three), 4u);  // one past its end
  CHECK_EQ(std2::lower_bound(v.slice(), seven), 5u);
  CHECK_EQ(std2::upper_bound(v.slice(), seven), 6u);
  CHECK_EQ(std2::lower_bound(v.slice(), eight), 6u);
  CHECK_EQ(std2::upper_bound(v.slice(), eight), 6u);
  std2::vector<int> empty { };
  CHECK_EQ(std2::lower_bound(empty.slice(), one), 0u);
  CHECK_EQ(std2::upper_bound(empty.slice(), one), 0u);
  std2::vector<int> single { 4 };
  CHECK_EQ(std2::lower_bound(single.slice(), three), 0u);
  CHECK_EQ(std2::lower_bound(single.slice(), seven), 1u);
  CHECK_EQ(std2::upper_bound(single.slice(), three), 0u);
  CHECK_EQ(std2::upper_bound(single.slice(), seven), 1u);
  // Against a straightforward count, for every probe in a longer slice.
  std2::vector<int> many { };
  for (int i = 0; i < 100; ++i) mut many.push_back(i / 3);
  for (int probe = -1; probe < 36; ++probe) {
    std::size_t below = 0, not_above = 0;
    for (std::size_t i = 0; i < many.size(); ++i) {
      if (many[i] < probe) ++below;
      if (!(probe < many[i])) ++not_above;
    }
    CHECK_EQ(std2::lower_bound(many.slice(), probe), below);
    CHECK_EQ(std2::upper_bound(many.slice(), probe), not_above);
  }
}

void binary_search() safe {
  std2::vector<int> v { 1, 3, 5, 7 };
  for (int probe = 0; probe < 9; ++probe)
    CHECK_EQ(std2::binary_search(v.slice(), probe), probe % 2 == 1 && probe <= 7);
  std2::vector<int> empty { };
  int one = 1;
  CHECK(!std2::binary_search(empty.slice(), one));
  std2::vector<std2::string> words { };
  mut words.push_back(std2::string("apple"));
  mut words.push_back(std2::string("fig"));
  std2::string fig("fig");
  std2::string kiwi("kiwi");
  CHECK(std2::binary_search(words.slice(), fig));
  CHECK(!std2::binary_search(words.slice(), kiwi));
}

void min_and_max_element() safe {
  std2::vector<int> v { 3, 1, 4, 1, 5, 5 };
  CHECK_EQ(at(std2::min_element(v.slice())), 1);      // the first smallest
  CHECK_EQ(at(std2::max_element(v.slice())), 4);      // the first largest
  std2::vector<int> empty { };
  CHECK_EQ(at(std2::min_element(empty.slice())), -1);
  CHECK_EQ(at(std2::max_element(empty.slice())), -1);
  std2::vector<int> one { 7 };
  CHECK_EQ(at(std2::min_element(one.slice())), 0);
  CHECK_EQ(at(std2::max_element(one.slice())), 0);
  std2::vector<int> same { 2, 2, 2 };
  CHECK_EQ(at(std2::min_element(same.slice())), 0);
  CHECK_EQ(at(std2::max_element(same.slice())), 0);
  std2::vector<int> ascending { 1, 2, 3 };
  CHECK_EQ(at(std2::min_element(ascending.slice())), 0);
  CHECK_EQ(at(std2::max_element(ascending.slice())), 2);
}

void fill() safe {
  std2::vector<int> v { 1, 2, 3 };
  int seven = 7;
  std2::fill(mut v.slice(), seven);
  CHECK_EQ(v[0] + v[1] + v[2], 21);
  std2::fill(std2::subslice(mut v.slice(), 1, 2), 0);
  CHECK_EQ(v[0], 7);
  CHECK_EQ(v[1], 0);
  CHECK_EQ(v[2], 7);
  std2::vector<int> empty { };
  std2::fill(mut empty.slice(), seven);
  {
    // Each element is replaced by a copy; the old elements are dropped.
    std2::vector<unit::counted> c { };
    for (int i = 0; i < 4; ++i) mut c.push_back(unit::counted(i));
    unit::counted nine(9);
    int before = unit::copies();
    std2::fill(mut c.slice(), nine);
    CHECK_EQ(unit::copies(), before + 4);
    CHECK_EQ(unit::live(), 5);
    CHECK_EQ(c[3].value, 9);
    std2::vector<std2::string> words { };
    mut words.resize(3, std2::string("a long enough string to own memory"));
    std2::string z("z");
    std2::fill(mut words.slice(), z);
    CHECK(words[2] == std2::string_view("z"));
  }
  CHECK_EQ(unit::live(), 0);
}

void copy() safe {
  std2::vector<int> from { 1, 2, 3 };
  std2::vector<int> to { 0, 0, 0 };
  std2::copy(from.slice(), mut to.slice());
  CHECK(to == from);
  // Between parts of two vectors.
  std2::vector<int> wide { 9, 9, 9, 9, 9 };
  std2::copy(std2::subslice(from.slice(), 1, 3), std2::subslice(mut wide.slice(), 2, 4));
  CHECK_EQ(wide[1], 9);
  CHECK_EQ(wide[2], 2);
  CHECK_EQ(wide[3], 3);
  CHECK_EQ(wide[4], 9);
  // Nothing to copy.
  std2::vector<int> empty { };
  std2::vector<int> empty2 { };
  std2::copy(empty.slice(), mut empty2.slice());
  {
    // Elements that own something are copied one by one, and the elements
    // they replace are dropped.
    std2::vector<unit::counted> a { };
    std2::vector<unit::counted> b { };
    for (int i = 0; i < 3; ++i) {
      mut a.push_back(unit::counted(i));
      mut b.push_back(unit::counted(100));
    }
    int before = unit::copies();
    std2::copy(a.slice(), mut b.slice());
    CHECK_EQ(unit::copies(), before + 3);
    CHECK_EQ(unit::live(), 6);
    CHECK_EQ(b[2].value, 2);
    std2::vector<std2::string> s { };
    std2::vector<std2::string> t { };
    mut s.push_back(std2::string("source"));
    mut t.push_back(std2::string("target that is longer"));
    std2::copy(s.slice(), mut t.slice());
    CHECK(t[0] == std2::string_view("source"));
    CHECK(s[0] == std2::string_view("source"));
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  find();
  bounds();
  binary_search();
  min_and_max_element();
  fill();
  copy();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
