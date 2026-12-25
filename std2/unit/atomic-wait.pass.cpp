// std2::atomic: compare_exchange with an order for a success and one for a
// failure, fetch_max and fetch_min, and wait and notify between threads.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using std2::atomic;
using order = std::memory_order;

void exchange() safe {
  atomic<int> a(5);
  int expected = 4;
  CHECK(!a.compare_exchange_strong(^expected, 6, order::acq_rel, order::acquire));
  CHECK_EQ(expected, 5);
  CHECK(a.compare_exchange_strong(^expected, 6, order::release, order::relaxed));
  while (!a.compare_exchange_weak(^expected, 7, order::seq_cst, order::seq_cst)) { }
  CHECK_EQ(a.load(), 7);
}

void extremes() safe {
  atomic<int> a(5);
  CHECK_EQ(a.fetch_max(3), 5);
  CHECK_EQ(a.fetch_max(9), 5);
  CHECK_EQ(a.fetch_min(12), 9);
  CHECK_EQ(a.fetch_min(-1, order::relaxed), 9);
  CHECK_EQ(a.load(), -1);
}

void threads() safe {
  atomic<int> turn(0), highest(0);
  // Each side waits for its own turn and then gives the other its turn.
  std2::thread::scope(
    [t = ^const turn, h = ^const highest]() safe {
      for (int i = 0; i < 100; ++i) {
        while (t->load() != 2 * i) t->wait(2 * i - 1);
        h->fetch_max(i);
        t->store(2 * i + 1);
        t->notify_one();
      }
    },
    [t = ^const turn, h = ^const highest]() safe {
      for (int i = 0; i < 100; ++i) {
        while (t->load() != 2 * i + 1) t->wait(2 * i);
        h->fetch_max(1000 - i);
        t->store(2 * i + 2);
        t->notify_all();
      }
    });
  CHECK_EQ(turn.load(), 200);
  CHECK_EQ(highest.load(), 1000);
}

int main() safe {
  exchange();
  extremes();
  threads();
}
