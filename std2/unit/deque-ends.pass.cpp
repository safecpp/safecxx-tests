// std2::deque at both ends: construction, size / empty, push_back,
// push_front, pop_front, pop_back, front, back, operator[], on empty,
// one-element and larger deques.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void empty_deque() safe {
  std2::deque<int> d{};
  CHECK_EQ(d.size(), 0u);
  CHECK(d.empty());
  CHECK(mut d.pop_front().is_none());
  CHECK(mut d.pop_back().is_none());
  mut d.clear();
  CHECK(d.empty());
}

void push_back_pop_front() safe {
  std2::deque<int> d{};
  for (int i = 0; i < 10; ++i) {
    mut d.push_back(i);
    CHECK_EQ(d.size(), (std::size_t)i + 1);
    CHECK_EQ(*d.front(), 0);
    CHECK_EQ(*d.back(), i);
  }
  CHECK(!d.empty());
  for (int i = 0; i < 10; ++i) CHECK_EQ(mut d.pop_front().or_panic(), i);
  CHECK(d.empty());
  CHECK(mut d.pop_front().is_none());
}

void push_front_pop_back() safe {
  std2::deque<int> d{};
  // The first push at the front of a deque with no buffer yet.
  mut d.push_front(0);
  CHECK_EQ(*d.front(), 0);
  CHECK_EQ(*d.back(), 0);
  for (int i = 1; i < 10; ++i) {
    mut d.push_front(i);
    CHECK_EQ(*d.front(), i);
    CHECK_EQ(*d.back(), 0);
  }
  for (int i = 0; i < 10; ++i) CHECK_EQ(mut d.pop_back().or_panic(), i);
  CHECK(mut d.pop_back().is_none());
}

void both_ends() safe {
  std2::deque<int> d{};
  mut d.push_back(2);
  mut d.push_front(1);
  mut d.push_back(3);
  mut d.push_front(0);
  CHECK_EQ(d.size(), 4u);
  for (std::size_t i = 0; i < 4; ++i) CHECK_EQ(d[i], (int)i);
  CHECK_EQ(mut d.pop_back().or_panic(), 3);
  CHECK_EQ(mut d.pop_front().or_panic(), 0);
  CHECK_EQ(mut d.pop_back().or_panic(), 2);
  CHECK_EQ(mut d.pop_front().or_panic(), 1);
  CHECK(d.empty());
}

void one_element() safe {
  std2::deque<int> d{};
  mut d.push_back(7);
  // The front and the back are the same element.
  *mut d.front() = 8;
  CHECK_EQ(*d.back(), 8);
  *mut d.back() = 9;
  CHECK_EQ(*d.front(), 9);
  CHECK_EQ(d[0], 9);
  CHECK_EQ(mut d.pop_back().or_panic(), 9);
  CHECK(d.empty());
  mut d.push_front(1);
  CHECK_EQ(mut d.pop_front().or_panic(), 1);
  CHECK(d.empty());
}

void front_back_and_subscript_write() safe {
  std2::deque<int> d{};
  for (int i = 0; i < 5; ++i) mut d.push_back(i);
  *mut d.front() = 10;
  *mut d.back() = 40;
  mut d[2] = 20;
  CHECK_EQ(d[0], 10);
  CHECK_EQ(d[1], 1);
  CHECK_EQ(d[2], 20);
  CHECK_EQ(d[3], 3);
  CHECK_EQ(d[4], 40);
  // Reads through a shared borrow of the deque.
  const std2::deque<int>^ shared = ^const d;
  CHECK_EQ(*shared.front(), 10);
  CHECK_EQ(*shared.back(), 40);
  CHECK_EQ(shared[2], 20);
  CHECK_EQ(shared.size(), 5u);
}

void strings() safe {
  std2::deque<std2::string> d{};
  mut d.push_back(std2::string("b"));
  mut d.push_front(std2::string("a"));
  mut d.push_back(std2::string("c"));
  mut d.front().append("!");
  mut d[1].append("?");
  CHECK(*d.front() == std2::string_view("a!"));
  CHECK(d[1] == std2::string_view("b?"));
  std2::string last = mut d.pop_back().or_panic();
  CHECK(last == std2::string_view("c"));
  CHECK_EQ(d.size(), 2u);
}

int main() safe {
  empty_deque();
  push_back_pop_front();
  push_front_pop_back();
  both_ends();
  one_element();
  front_back_and_subscript_write();
  strings();
  return 0;
}
