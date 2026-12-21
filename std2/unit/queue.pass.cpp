// std2::queue: push, pop, front, back, size / empty, copies, first in first
// out through many wraps of the deque under it, and that every element is
// dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

void empty_queue() safe {
  std2::queue<int> q{};
  CHECK_EQ(q.size(), 0u);
  CHECK(q.empty());
  CHECK(mut q.pop().is_none());
  CHECK(q.empty());
}

void first_in_first_out() safe {
  std2::queue<int> q{};
  mut q.push(1);
  CHECK_EQ(*q.front(), 1);
  CHECK_EQ(*q.back(), 1);
  mut q.push(2);
  mut q.push(3);
  CHECK_EQ(q.size(), 3u);
  CHECK(!q.empty());
  CHECK_EQ(*q.front(), 1);
  CHECK_EQ(*q.back(), 3);
  CHECK_EQ(mut q.pop().or_panic(), 1);
  CHECK_EQ(*q.front(), 2);
  CHECK_EQ(mut q.pop().or_panic(), 2);
  CHECK_EQ(mut q.pop().or_panic(), 3);
  CHECK(mut q.pop().is_none());
  CHECK(q.empty());
}

// Pushes and pops interleaved for long enough to wrap and grow many times.
void long_run() safe {
  std2::queue<int> q{};
  int next_in = 0;
  int next_out = 0;
  for (int round = 0; round < 200; ++round) {
    int pushes = round % 7 + 1;
    int pops = round % 5;
    for (int i = 0; i < pushes; ++i) mut q.push(next_in++);
    for (int i = 0; i < pops; ++i) {
      if (q.empty()) break;
      CHECK_EQ(mut q.pop().or_panic(), next_out++);
    }
    CHECK_EQ(q.size(), (std::size_t)(next_in - next_out));
    if (!q.empty()) {
      CHECK_EQ(*q.front(), next_out);
      CHECK_EQ(*q.back(), next_in - 1);
    }
  }
  while (!q.empty()) CHECK_EQ(mut q.pop().or_panic(), next_out++);
  CHECK_EQ(next_out, next_in);
}

void copy_is_independent() safe {
  std2::queue<std2::string> q{};
  mut q.push(std2::string("a"));
  mut q.push(std2::string("b"));
  std2::queue<std2::string> copy = cpy q;
  mut copy.pop();
  mut copy.push(std2::string("c"));
  CHECK_EQ(q.size(), 2u);
  CHECK(*q.front() == std2::string_view("a"));
  CHECK(*q.back() == std2::string_view("b"));
  CHECK(*copy.front() == std2::string_view("b"));
  CHECK(*copy.back() == std2::string_view("c"));
}

void drops() safe {
  {
    std2::queue<counted> q{};
    for (int i = 0; i < 10; ++i) mut q.push(counted(i));
    CHECK_EQ(unit::live(), 10);
    {
      counted first = mut q.pop().or_panic();
      CHECK_EQ(first.value, 0);
      CHECK_EQ(unit::live(), 10);
    }
    CHECK_EQ(unit::live(), 9);
    // A popped element that nobody keeps is dropped at once.
    mut q.pop();
    CHECK_EQ(unit::live(), 8);
    {
      std2::queue<counted> copy = cpy q;
      CHECK_EQ(unit::live(), 16);
    }
    CHECK_EQ(unit::live(), 8);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  empty_queue();
  first_in_first_out();
  long_run();
  copy_is_independent();
  drops();
  return 0;
}
