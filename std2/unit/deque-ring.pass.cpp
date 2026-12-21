// std2::deque's ring buffer: every position of the head, wrap-around at both
// ends, growth while the contents wrap, emptying and reuse, clear, copies of
// a wrapped deque, and that every element is dropped exactly once and in
// front-to-back order.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

// Whether d holds first, first + 1, ... in order.
bool counts_from(const std2::deque<int>^ d, int first) safe {
  for (std::size_t i = 0; i < d.size(); ++i)
    if (d[i] != first + (int)i) return false;
  return d.empty() || (*d.front() == first && *d.back() == first + (int)d.size() - 1);
}

// A queue of constant length slides once around a buffer of every small
// size, so the head visits every position and the contents wrap.
void head_in_every_position() safe {
  for (int length = 1; length <= 9; ++length) {
    std2::deque<int> d{};
    for (int i = 0; i < length; ++i) mut d.push_back(i);
    for (int step = 0; step < 40; ++step) {
      CHECK(counts_from(d, step));
      CHECK_EQ(mut d.pop_front().or_panic(), step);
      mut d.push_back(step + length);
      CHECK_EQ(d.size(), (std::size_t)length);
    }
  }
}

// The same, sliding the other way with push_front and pop_back.
void head_moving_backwards() safe {
  for (int length = 1; length <= 9; ++length) {
    std2::deque<int> d{};
    for (int i = 0; i < length; ++i) mut d.push_front(-i);
    for (int step = 0; step < 40; ++step) {
      CHECK(counts_from(d, -(length - 1) - step));
      CHECK_EQ(mut d.pop_back().or_panic(), -step);
      mut d.push_front(-(step + length));
    }
  }
}

// Growth from every head position: the buffer is full and wrapped when the
// next push doubles it.
void grows_while_wrapped() safe {
  for (int offset = 0; offset < 8; ++offset) {
    std2::deque<int> d{};
    // Move the head to `offset` within the first buffer.
    for (int i = 0; i < offset; ++i) {
      mut d.push_back(0);
      mut d.pop_front();
    }
    for (int i = 0; i < 100; ++i) {
      mut d.push_back(i);
      CHECK(counts_from(d, 0));
    }
    CHECK_EQ(d.size(), 100u);
  }
  // And growth caused by push_front.
  for (int offset = 0; offset < 8; ++offset) {
    std2::deque<int> d{};
    for (int i = 0; i < offset; ++i) {
      mut d.push_front(0);
      mut d.pop_back();
    }
    for (int i = 0; i < 100; ++i) {
      mut d.push_front(-i);
      CHECK(counts_from(d, -i));
    }
  }
}

void empty_then_reuse() safe {
  std2::deque<int> d{};
  for (int round = 0; round < 5; ++round) {
    for (int i = 0; i < 7; ++i) mut d.push_back(i);
    for (int i = 0; i < 7; ++i) CHECK_EQ(mut d.pop_front().or_panic(), i);
    CHECK(d.empty());
    CHECK(mut d.pop_front().is_none());
    CHECK(mut d.pop_back().is_none());
    for (int i = 0; i < 7; ++i) mut d.push_front(i);
    for (int i = 0; i < 7; ++i) CHECK_EQ(mut d.pop_back().or_panic(), i);
    CHECK(d.empty());
  }
}

void clear_then_reuse() safe {
  std2::deque<int> d{};
  for (int i = 0; i < 6; ++i) mut d.push_back(i);
  for (int i = 0; i < 4; ++i) mut d.pop_front();
  for (int i = 6; i < 10; ++i) mut d.push_back(i);
  mut d.clear();
  CHECK(d.empty());
  CHECK(mut d.pop_front().is_none());
  mut d.clear();
  mut d.push_front(2);
  mut d.push_back(3);
  mut d.push_front(1);
  CHECK(counts_from(d, 1));
  CHECK_EQ(d.size(), 3u);
}

void copy_of_a_wrapped_deque() safe {
  std2::deque<int> d{};
  for (int i = 0; i < 6; ++i) mut d.push_back(i);
  for (int i = 0; i < 5; ++i) mut d.pop_front();
  for (int i = 6; i < 12; ++i) mut d.push_back(i);
  CHECK(counts_from(d, 5));
  std2::deque<int> copy = cpy d;
  CHECK_EQ(copy.size(), d.size());
  CHECK(counts_from(copy, 5));
  // Independent of the original.
  *mut copy.front() = 99;
  mut copy.push_back(0);
  mut d.pop_back();
  CHECK_EQ(*d.front(), 5);
  CHECK_EQ(d.size(), 6u);
  CHECK_EQ(copy.size(), 8u);
  std2::deque<int> empty{};
  std2::deque<int> empty_copy = cpy empty;
  CHECK(empty_copy.empty());
  mut empty_copy.push_back(1);
  CHECK(empty.empty());
}

// Records the order in which its elements are dropped.
struct ordered/(a) {
  int id;
  const std2::cell<int>^/a log;
  ordered(int i, const std2::cell<int>^/a l) safe : id(i), log(l) { }
  ~ordered() safe { log.set(log.get() * 10 + id); }
};

void drops() safe {
  {
    std2::deque<counted> d{};
    for (int i = 0; i < 6; ++i) mut d.push_back(counted(i));
    for (int i = 0; i < 4; ++i) mut d.pop_front();
    CHECK_EQ(unit::live(), 2);
    // Grow while wrapped: elements are relocated, not copied or dropped.
    int before = unit::copies();
    for (int i = 0; i < 30; ++i) mut d.push_back(counted(i));
    for (int i = 0; i < 30; ++i) mut d.push_front(counted(i));
    CHECK_EQ(unit::live(), 62);
    CHECK_EQ(unit::copies(), before);
    {
      counted a = mut d.pop_front().or_panic();
      counted b = mut d.pop_back().or_panic();
      CHECK_EQ(unit::live(), 62);
    }
    CHECK_EQ(unit::live(), 60);
    {
      std2::deque<counted> copy = cpy d;
      CHECK_EQ(unit::live(), 120);
      CHECK_EQ(unit::copies(), before + 60);
      mut copy.clear();
      CHECK_EQ(unit::live(), 60);
      mut copy.push_back(counted(1));
    }
    CHECK_EQ(unit::live(), 60);
    // Assigning through a borrow drops the element that was there.
    mut d[3] = counted(1000);
    *mut d.front() = counted(1001);
    *mut d.back() = counted(1002);
    CHECK_EQ(unit::live(), 60);
    std2::deque<counted> moved = rel d;
    CHECK_EQ(unit::live(), 60);
    CHECK_EQ(moved.size(), 60u);
  }
  CHECK_EQ(unit::live(), 0);
}

void drop_order() safe {
  std2::cell<int> log(0);
  {
    std2::deque<ordered> d{};
    mut d.push_back(ordered(2, ^const log));
    mut d.push_back(ordered(3, ^const log));
    mut d.push_front(ordered(1, ^const log));
    mut d.clear();
    // clear drops front to back.
    CHECK_EQ(log.get(), 123);
    log.set(0);
    mut d.push_back(ordered(5, ^const log));
    mut d.push_front(ordered(4, ^const log));
  }
  // So does the destructor.
  CHECK_EQ(log.get(), 45);
}

int main() safe {
  head_in_every_position();
  head_moving_backwards();
  grows_while_wrapped();
  empty_then_reuse();
  clear_then_reuse();
  copy_of_a_wrapped_deque();
  drops();
  drop_order();
  return 0;
}
