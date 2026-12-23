// std2::semaphore: at most as many threads as it has permits get through, the
// others wait; try_acquire and try_acquire_for don't wait for ever.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#include <limits>

#feature on safety

namespace chrono = std2::chrono;

void one_thread() safe {
  std2::semaphore s(2);
  s.acquire();
  CHECK(s.try_acquire());
  CHECK(!s.try_acquire());
  auto start = chrono::steady_clock::now();
  CHECK(!s.try_acquire_for(chrono::milliseconds(20)));
  CHECK((chrono::steady_clock::now() - start) >= chrono::milliseconds(20));
  CHECK(!s.try_acquire_for(chrono::milliseconds(-1)));
  s.release();
  CHECK(s.try_acquire_for(chrono::milliseconds(0)));
  s.release(0);
  CHECK(!s.try_acquire());
  // Permits can be added that were never taken.
  s.release(3);
  s.acquire();
  s.acquire();
  s.acquire();
  CHECK(!s.try_acquire());
}

// Ten threads, of which three at a time get in.
void limit() safe {
  const std2::semaphore s(3);
  const std2::atomic<int> inside(0);
  const std2::atomic<int> most(0);
  std2::thread::scope_each(std2::views::iota(0, 10),
                           [s = ^const s, inside = ^const inside, most = ^const most](int) safe {
    for (int i : std2::views::iota(0, 20)) {
      s->acquire();
      int now = ++*inside;
      int seen = most->load();
      while (now > seen && !most->compare_exchange_weak(^seen, now)) { }
      std2::this_thread::yield();
      --*inside;
      s->release();
    }
  });
  CHECK_EQ(inside.load(), 0);
  CHECK(most.load() >= 1 && most.load() <= 3);
}

// The longest timeout is a long wait, not one that is already over.
void woken() safe {
  std2::arc<std2::semaphore> s(std2::semaphore(0));
  auto h = std2::thread::spawn([s = cpy s]() safe {
    return s->try_acquire_for(chrono::nanoseconds(std::numeric_limits<std::int64_t>::max()));
  });
  std2::this_thread::sleep_for(chrono::milliseconds(20));
  s->release();
  CHECK((rel h).join());
}

int main() safe {
  one_thread();
  limit();
  woken();
}
