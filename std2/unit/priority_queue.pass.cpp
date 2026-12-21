// std2::priority_queue: push, pop (greatest first), top, size, empty and
// clear, with the default order, with a comparison of the caller's, and with
// one that contradicts itself (every element still comes out exactly once).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void basics() safe {
  std2::priority_queue<int> q { };
  CHECK(q.empty());
  CHECK_EQ(q.size(), 0u);
  CHECK(mut q.pop().is_none());
  mut q.push(3);
  CHECK_EQ(*q.top(), 3);
  mut q.push(5);
  CHECK_EQ(*q.top(), 5);
  mut q.push(1);
  mut q.push(4);
  CHECK_EQ(*q.top(), 5);
  CHECK_EQ(q.size(), 4u);
  CHECK(!q.empty());
  CHECK_EQ(mut q.pop().or_panic(), 5);
  CHECK_EQ(mut q.pop().or_panic(), 4);
  CHECK_EQ(*q.top(), 3);
  CHECK_EQ(mut q.pop().or_panic(), 3);
  CHECK_EQ(mut q.pop().or_panic(), 1);
  CHECK(mut q.pop().is_none());
  CHECK(q.empty());
  mut q.push(2);
  CHECK_EQ(mut q.pop().or_panic(), 2);
}

// Whatever order the elements go in, they come out greatest first.
void pops_in_order() safe {
  for (std::size_t n = 0; n < 60; ++n) {
    std2::priority_queue<int> q { };
    unsigned state = 99 + (unsigned)n;
    long pushed = 0;
    for (std::size_t i = 0; i < n; ++i) {
      state = state * 1103515245u + 12345u;
      int x = (int)((state >> 16) % 25);
      pushed += x;
      mut q.push(x);
      CHECK_EQ(q.size(), i + 1);
    }
    long popped = 0;
    int last = 1000;
    for (std::size_t i = 0; i < n; ++i) {
      CHECK(!(last < *q.top()));
      int x = mut q.pop().or_panic();
      CHECK(!(last < x));
      last = x;
      popped += x;
    }
    CHECK_EQ(popped, pushed);
    CHECK(q.empty());
  }
  // Already ascending, already descending, all equal.
  std2::priority_queue<int> up { };
  for (int i = 0; i < 20; ++i) mut up.push(i);
  for (int i = 19; i >= 0; --i) CHECK_EQ(mut up.pop().or_panic(), i);
  std2::priority_queue<int> down { };
  for (int i = 19; i >= 0; --i) mut down.push(i);
  for (int i = 19; i >= 0; --i) CHECK_EQ(mut down.pop().or_panic(), i);
  std2::priority_queue<int> same { };
  for (int i = 0; i < 9; ++i) mut same.push(4);
  for (int i = 0; i < 9; ++i) CHECK_EQ(mut same.pop().or_panic(), 4);
}

struct greater {
  bool operator()(self const^, const int^ a, const int^ b) safe { return *b < *a; }
};

void custom_order() safe {
  // The least element first.
  std2::priority_queue<int, greater> least { };
  mut least.push(3);
  mut least.push(1);
  mut least.push(2);
  CHECK_EQ(*least.top(), 1);
  CHECK_EQ(mut least.pop().or_panic(), 1);
  CHECK_EQ(mut least.pop().or_panic(), 2);
  CHECK_EQ(mut least.pop().or_panic(), 3);
  // An ordering object passed in, here one with state.
  struct by_distance {
    int centre;
    bool operator()(self const^, const int^ a, const int^ b) safe {
      int da = *a < self->centre ? self->centre - *a : *a - self->centre;
      int db = *b < self->centre ? self->centre - *b : *b - self->centre;
      return da < db;
    }
  };
  std2::priority_queue<int, by_distance> far(by_distance{10});
  mut far.push(9);
  mut far.push(30);
  mut far.push(11);
  mut far.push(0);
  CHECK_EQ(mut far.pop().or_panic(), 30);
  CHECK_EQ(mut far.pop().or_panic(), 0);
}

void owning_elements() safe {
  {
    std2::priority_queue<unit::counted> q { };
    for (int i = 0; i < 20; ++i) mut q.push(unit::counted((i * 7) % 20));
    int before = unit::copies();
    CHECK_EQ(unit::live(), 20);
    CHECK_EQ(q.top().value, 19);
    {
      unit::counted top = mut q.pop().or_panic();
      CHECK_EQ(top.value, 19);
    }
    CHECK_EQ(unit::live(), 19);
    CHECK_EQ(unit::copies(), before);
    mut q.clear();
    CHECK_EQ(unit::live(), 0);
    CHECK(q.empty());
    mut q.push(unit::counted(1));
    mut q.push(unit::counted(2));
    std2::priority_queue<std2::string> words { };
    mut words.push(std2::string("fig"));
    mut words.push(std2::string("pear"));
    mut words.push(std2::string("apple"));
    CHECK(*words.top() == std2::string_view("pear"));
    std2::string first = mut words.pop().or_panic();
    CHECK(first == std2::string_view("pear"));
    CHECK(*words.top() == std2::string_view("fig"));
  }
  CHECK_EQ(unit::live(), 0);
}

struct contradictory {
  bool operator()(self const^, const unit::counted^ a, const unit::counted^ b) safe {
    return (a->value * 5 + b->value * 3) % 7 < 4;
  }
};

void inconsistent_order() safe {
  {
    std2::priority_queue<unit::counted, contradictory> q { };
    for (int i = 0; i < 50; ++i) mut q.push(unit::counted(i));
    CHECK_EQ(q.size(), 50u);
    long sum = 0;
    for (int i = 0; i < 50; ++i) sum += mut q.pop().or_panic().value;
    CHECK_EQ(sum, 1225);
    CHECK(mut q.pop().is_none());
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  basics();
  pops_in_order();
  custom_order();
  owning_elements();
  inconsistent_order();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
