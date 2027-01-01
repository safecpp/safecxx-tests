// std2::initializer_list, which a braced list becomes: size, slice, data,
// next (which takes the elements out), advance, and the destruction of the
// elements nobody took.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

constexpr int total(std2::initializer_list<int> list) safe {
  int sum = 0;
  for (;;) {
    auto item = mut list.next();
    if (item.is_none()) break;
    sum += (rel item).or_panic();
  }
  CHECK_EQ(list.size(), 0u);
  return sum;
}

constexpr std::size_t count(std2::initializer_list<int> list) safe {
  return list.size();
}

constexpr int through_slice(std2::initializer_list<int> list) safe {
  const [int; dyn]^ s = list.slice();
  int sum = 0;
  for (std::size_t i = 0; i < (*s)~length; ++i) sum += s[i];
  [int; dyn]^ w = mut list.slice();
  if ((*w)~length != 0) w[0] = 100;
  CHECK_EQ(list.size(), (*list.slice())~length);
  return sum + (list.size() ? mut list.next().or_panic() : 0);
}

// Takes the first n elements; the list drops the rest.
int take(std2::initializer_list<unit::counted> list, int n) safe {
  int sum = 0;
  for (int i = 0; i < n; ++i) {
    unit::counted c = mut list.next().or_panic();
    sum += c.value;
  }
  return sum;
}

void ints() safe {
  CHECK_EQ(total({ 1, 2, 3 }), 6);
  CHECK_EQ(total({ 5 }), 5);
  CHECK_EQ(count({ 1, 2, 3, 4 }), 4u);
  CHECK_EQ(through_slice({ 1, 2, 3 }), 106);
}

constexpr void default_constructed() safe {
  std2::initializer_list<int> none { };
  CHECK_EQ(none.size(), 0u);
  CHECK(mut none.next().is_none());
  CHECK_EQ((*none.slice())~length, 0u);
  CHECK(none.data() == nullptr);
}

void elements_dropped_once() safe {
  CHECK_EQ(take({ unit::counted(1), unit::counted(2), unit::counted(3) }, 3), 6);
  CHECK_EQ(unit::live(), 0);
  CHECK_EQ(take({ unit::counted(1), unit::counted(2), unit::counted(3) }, 1), 1);
  CHECK_EQ(unit::live(), 0);
  CHECK_EQ(take({ unit::counted(1), unit::counted(2) }, 0), 0);
  CHECK_EQ(unit::live(), 0);
}

// A vector built from a list takes every element, relocating them.
void into_vector() safe {
  {
    int before = unit::copies();
    std2::vector<unit::counted> v { unit::counted(1), unit::counted(2), unit::counted(3) };
    CHECK_EQ(v.size(), 3u);
    CHECK_EQ(unit::live(), 3);
    CHECK_EQ(unit::copies(), before);
    std2::vector<std2::string> s { std2::string("a"), std2::string("b") };
    CHECK(s[1] == std2::string_view("b"));
  }
  CHECK_EQ(unit::live(), 0);
}

// data() and advance() are what a container uses to take the elements in
// one piece.
constexpr void data_and_advance(std2::initializer_list<int> list) safe {
  CHECK_EQ(list.size(), 3u);
  unsafe {
    const int* p = list.data();
    CHECK_EQ(p[0] + p[1] + p[2], 6);
    int* q = mut list.data();
    CHECK_EQ(q[2], 3);
    mut list.advance(2);
  }
  CHECK_EQ(list.size(), 1u);
  CHECK_EQ(mut list.next().or_panic(), 3);
}

// Assigning a list destroys the elements the old one has left, and relocates
// the new list in.
void assigned() safe {
  {
    std2::initializer_list<unit::counted> a = { unit::counted(1), unit::counted(2) };
    std2::initializer_list<unit::counted> b = { unit::counted(3) };
    CHECK_EQ(unit::live(), 3);
    a = rel b;
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(a.size(), 1u);
    CHECK_EQ(take(rel a, 1), 3);
    CHECK_EQ(unit::live(), 0);
  }
  CHECK_EQ(unit::live(), 0);
  std2::initializer_list<int> c = { 1, 2 };
  std2::initializer_list<int> d = { 3, 4, 5 };
  c = rel d;
  CHECK_EQ(total(rel c), 12);
  std2::initializer_list<int> e { };
  CHECK_EQ((e = { 6, 7 }).size(), 2u);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(default_constructed);

int main() safe {
  assigned();
  ints();
  default_constructed();
  elements_dropped_once();
  into_vector();
  data_and_advance({ 1, 2, 3 });
  CHECK_EQ(unit::live(), 0);
  return 0;
}
