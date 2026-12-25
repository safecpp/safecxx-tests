// std2::deque in the middle: insert, remove, truncate, resize, reserve,
// shrink_to_fit, retain and retain_mut, with the ring buffer starting at every
// position. Each result is compared with a vector's.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;
using std2::deque;
using std2::vector;

// The numbers 0 to n - 1, in a buffer whose first element is at position head.
deque<counted> make(int n, int head) safe {
  deque<counted> d{};
  mut d.reserve(8);
  for (int i = 0; i < head; ++i) mut d.push_back(counted(-1));
  for (int i = 0; i < head; ++i) mut d.pop_front();
  for (int i = 0; i < n; ++i) mut d.push_back(counted(i));
  return rel d;
}
vector<int> numbers(int n) safe {
  vector<int> v{};
  for (int i = 0; i < n; ++i) mut v.push_back(i);
  return rel v;
}
bool same(const deque<counted>^ d, const vector<int>^ v) safe {
  if (d->size() != v->size()) return false;
  for (std::size_t i = 0; i < v->size(); ++i)
    if ((*d)[i].value != (*v)[i]) return false;
  return true;
}

void insert_remove() safe {
  for (int head = 0; head < 8; ++head)
    for (int n = 0; n <= 8; ++n)
      for (int at = 0; at <= n; ++at) {
        deque<counted> d = make(n, head);
        vector<int> v = numbers(n);
        mut d.insert(std::size_t(at), counted(99));
        mut v.insert(std::size_t(at), 99);
        CHECK(same(^d, ^v));
        counted c = mut d.remove(std::size_t(n - at));
        CHECK_EQ(c.value, mut v.remove(std::size_t(n - at)));
        CHECK(same(^d, ^v));
      }
}

void sizes() safe {
  for (int head = 0; head < 8; ++head) {
    deque<counted> d = make(6, head);
    mut d.truncate(9);
    CHECK_EQ(d.size(), 6u);
    mut d.truncate(4);
    CHECK(same(^d, ^numbers(4)));
    CHECK_EQ(unit::live(), 4);
    mut d.resize(2, counted(0));
    CHECK(same(^d, ^numbers(2)));
    mut d.resize(12, counted(7));
    CHECK(d.size() == 12 && d[1].value == 1 && d[2].value == 7 && d[11].value == 7);
    mut d.resize(12, counted(8));
    CHECK_EQ(d[11].value, 7);
    std::size_t room = d.capacity();
    mut d.reserve(3);
    CHECK_EQ(d.capacity(), room);
    mut d.shrink_to_fit();
    CHECK(d.capacity() == 12 && d[2].value == 7);
    mut d.push_front(counted(5));
    CHECK(d.size() == 13 && d[0].value == 5 && d[12].value == 7);
    mut d.clear();
    mut d.shrink_to_fit();
    CHECK_EQ(d.capacity(), 0u);
    mut d.shrink_to_fit();
    mut d.push_back(counted(1));
    CHECK_EQ(d[0].value, 1);
  }
}

void retaining() safe {
  for (int head = 0; head < 8; ++head) {
    deque<counted> d = make(8, head);
    mut d.retain([](const counted^ c) safe { return c->value % 3 != 0; });
    CHECK(same(^d, ^vector<int>{1, 2, 4, 5, 7}));
    int seen = 0;
    mut d.retain_mut([n = ^seen](counted^ c) mutable safe {
      ++*n;
      c->value *= 10;
      return c->value < 50;
    });
    CHECK(same(^d, ^vector<int>{10, 20, 40}));
    CHECK_EQ(seen, 5);
    mut d.retain([](const counted^) safe { return false; });
    CHECK(d.empty());
    mut d.retain([](const counted^) safe { return true; });
  }
}

int main() safe {
  insert_remove();
  sizes();
  retaining();
  CHECK_EQ(unit::live(), 0);
}
