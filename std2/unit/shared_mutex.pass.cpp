// std2::shared_mutex: lock and lock_shared with their guards, try_lock and
// try_lock_shared in each state from the holding thread and from another,
// readers together, writers alone, release on every path.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void exclusive_guard() safe {
  std2::shared_mutex<int> m(1);
  {
    auto guard = m.lock();
    CHECK_EQ(*guard, 1);
    *mut guard = 2;
    int^ r = mut guard.borrow();
    *r = 3;
    const auto^ view = ^const guard;
    CHECK_EQ(*view.borrow(), 3);
    CHECK_EQ(**view, 3);
  }
  CHECK_EQ(*m.lock_shared(), 3);
}

void shared_guard() safe {
  std2::shared_mutex<std2::string> m(std2::string("read"));
  auto guard = m.lock_shared();
  CHECK_EQ((*guard).size(), 4u);
  CHECK(*guard.borrow() == std2::string_view("read"));
}

// From the thread that holds a guard, both try forms report the mutex taken,
// whichever kind of guard it holds.
void try_from_holder() safe {
  std2::shared_mutex<int> m(0);
  {
    auto reader = m.lock_shared();
    CHECK(m.try_lock().is_none());
    CHECK(m.try_lock_shared().is_none());
  }
  {
    auto writer = m.lock();
    CHECK(m.try_lock().is_none());
    CHECK(m.try_lock_shared().is_none());
  }
  {
    auto writer = m.try_lock();
    CHECK(writer.is_some());
    CHECK(m.try_lock().is_none());
    CHECK(m.try_lock_shared().is_none());
  }
  {
    auto reader = m.try_lock_shared();
    CHECK(reader.is_some());
    CHECK(m.try_lock().is_none());
  }
  CHECK(m.try_lock().is_some());
  CHECK(m.try_lock_shared().is_some());
}

void released_on_every_path() safe {
  std2::shared_mutex<int> m(0);
  auto w = m.lock();
  drp w;
  auto r = m.lock_shared();
  drp r;
  {
    auto first = m.lock();
    auto second = rel first;
  }
  {
    auto first = m.lock_shared();
    auto second = rel first;
  }
  {
    auto guard = m.try_lock().or_panic();
    *mut guard = 4;
  }
  {
    auto guard = m.try_lock_shared().or_panic();
    CHECK_EQ(*guard, 4);
  }
  CHECK(m.try_lock().is_some());
}

void owns_value() safe {
  {
    std2::shared_mutex<unit::counted> m(unit::counted(1));
    CHECK_EQ(unit::live(), 1);
    std2::shared_mutex<unit::counted> moved = rel m;
    CHECK_EQ(moved.lock_shared().borrow().value, 1);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

struct shared {
  std2::shared_mutex<long> value;
  std2::atomic<int> got_exclusive;
  std2::atomic<int> got_shared;
  std2::latch held;
  std2::latch release;
  shared() safe : value(0), got_exclusive(-1), got_shared(-1), held(1), release(1) { }
};

// Records what the try forms give this thread.
void try_both(std2::arc<shared> s) safe {
  {
    auto guard = s->value.try_lock();
    s->got_exclusive.store(guard.is_some() ? 1 : 0);
  }
  {
    auto guard = s->value.try_lock_shared();
    s->got_shared.store(guard.is_some() ? 1 : 0);
  }
}

void check_other_thread(const std2::arc<shared>^ s, int exclusive, int shared_mode) safe {
  std2::thread t(try_both, cpy *s);
  t rel.join();
  CHECK_EQ((*s)->got_exclusive.load(), exclusive);
  CHECK_EQ((*s)->got_shared.load(), shared_mode);
}

void try_across_threads() safe {
  std2::arc<shared> s(shared{});
  // Free: another thread gets either.
  check_other_thread(^const s, 1, 1);
  {
    // A reader lets other readers in and keeps writers out.
    auto reader = s->value.lock_shared();
    check_other_thread(^const s, 0, 1);
  }
  {
    // A writer keeps everyone out.
    auto writer = s->value.lock();
    check_other_thread(^const s, 0, 0);
  }
  check_other_thread(^const s, 1, 1);
}

// Holds a shared guard until told to let go.
void read_and_hold(std2::arc<shared> s) safe {
  auto guard = s->value.lock_shared();
  s->held.count_down();
  s->release.wait();
}

// Two threads hold the mutex in shared mode at the same time.
void readers_together() safe {
  std2::arc<shared> s(shared{});
  std2::thread t(read_and_hold, cpy s);
  s->held.wait();
  {
    auto mine = s->value.lock_shared();
    CHECK_EQ(*mine, 0L);
  }
  CHECK(s->value.try_lock().is_none());
  s->release.count_down();
  t rel.join();
  CHECK(s->value.try_lock().is_some());
}

void add_many(std2::arc<shared> s) safe {
  for (int i = 0; i < 2000; ++i) {
    auto guard = s->value.lock();
    *mut guard = *guard + 1;
  }
}

void read_many(std2::arc<shared> s) safe {
  long last = 0;
  for (int i = 0; i < 2000; ++i) {
    auto guard = s->value.lock_shared();
    // The total only grows.
    if (*guard < last) std2::panic("shared_mutex value went backwards");
    last = *guard;
  }
}

void writers_alone() safe {
  std2::arc<shared> s(shared{});
  std2::thread w1(add_many, cpy s);
  std2::thread w2(add_many, cpy s);
  std2::thread r1(read_many, cpy s);
  std2::thread r2(read_many, cpy s);
  w1 rel.join();
  w2 rel.join();
  r1 rel.join();
  r2 rel.join();
  CHECK_EQ(*s->value.lock_shared(), 4000L);
}

int main() safe {
  exclusive_guard();
  shared_guard();
  try_from_holder();
  released_on_every_path();
  owns_value();
  try_across_threads();
  readers_together();
  writers_alone();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
