// std2::mutex: lock, the guard's borrow and *, try_lock in each state from
// the holding thread and from another, release on every path, the value
// owned and dropped once, and exclusion between threads.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void lock_and_read() safe {
  std2::mutex<int> m(5);
  auto guard = m.lock();
  CHECK_EQ(*guard, 5);
  CHECK_EQ(*guard.borrow(), 5);
}

void write_through_guard() safe {
  std2::mutex<int> m(1);
  {
    auto guard = m.lock();
    *mut guard = 2;
    CHECK_EQ(*guard, 2);
    int^ r = mut guard.borrow();
    *r = 3;
  }
  CHECK_EQ(*m.lock(), 3);
  std2::mutex<std2::string> s(std2::string("a"));
  {
    auto guard = s.lock();
    mut (*mut guard) += "b";
  }
  CHECK(*s.lock() == std2::string_view("ab"));
}

// The guard releases at the end of its scope, when dropped early, and when
// it was a temporary.
void released_on_every_path() safe {
  std2::mutex<int> m(0);
  {
    auto guard = m.lock();
    CHECK(m.try_lock().is_none());
  }
  CHECK(m.try_lock().is_some());
  auto early = m.lock();
  drp early;
  CHECK(m.try_lock().is_some());
  CHECK_EQ(*m.lock(), 0);
  CHECK(m.try_lock().is_some());
  // A guard from try_lock holds the mutex like any other.
  {
    auto held = m.try_lock();
    CHECK(held.is_some());
    CHECK(m.try_lock().is_none());
  }
  CHECK(m.try_lock().is_some());
  // A relocated guard still releases once.
  {
    auto first = m.lock();
    auto second = rel first;
    CHECK(m.try_lock().is_none());
  }
  CHECK(m.try_lock().is_some());
}

void try_lock_guard_is_usable() safe {
  std2::mutex<int> m(1);
  {
    auto guard = m.try_lock().or_panic();
    *mut guard = 9;
  }
  CHECK_EQ(*m.lock(), 9);
}

// The mutex owns its value and relocates with it.
void owns_value() safe {
  {
    std2::mutex<unit::counted> m(unit::counted(4));
    CHECK_EQ(unit::live(), 1);
    {
      auto guard = m.lock();
      mut guard.borrow().value = 5;
    }
    std2::mutex<unit::counted> moved = rel m;
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(moved.lock().borrow().value, 5);
    CHECK(moved.try_lock().is_some());
  }
  CHECK_EQ(unit::live(), 0);
}

struct shared {
  std2::mutex<long> total;
  std2::atomic<int> observed;
  std2::latch held;
  std2::latch release;
  shared() safe : total(0), observed(-1), held(1), release(1) { }
};

// Not atomic: only the lock keeps the additions from being lost.
void add_many(std2::arc<shared> s) safe {
  for (int i = 0; i < 2000; ++i) {
    auto guard = s->total.lock();
    *mut guard = *guard + 1;
  }
}

void excludes_threads() safe {
  std2::arc<shared> s(shared{});
  std2::thread t1(add_many, cpy s);
  std2::thread t2(add_many, cpy s);
  std2::thread t3(add_many, cpy s);
  add_many(cpy s);
  t1 rel.join();
  t2 rel.join();
  t3 rel.join();
  CHECK_EQ(*s->total.lock(), 8000L);
}

// Records whether try_lock got the mutex.
void try_from_other_thread(std2::arc<shared> s) safe {
  auto guard = s->total.try_lock();
  s->observed.store(guard.is_some() ? 1 : 0);
}

void try_lock_across_threads() safe {
  std2::arc<shared> s(shared{});
  {
    auto mine = s->total.lock();
    std2::thread t(try_from_other_thread, cpy s);
    t rel.join();
    CHECK_EQ(s->observed.load(), 0);
  }
  std2::thread t(try_from_other_thread, cpy s);
  t rel.join();
  CHECK_EQ(s->observed.load(), 1);
  // The other thread's guard was released when its function returned.
  CHECK(s->total.try_lock().is_some());
}

// Holds the lock until told to let go.
void hold(std2::arc<shared> s) safe {
  auto guard = s->total.lock();
  *mut guard = 77;
  s->held.count_down();
  s->release.wait();
}

// lock blocks while another thread holds the mutex, and gets it afterwards.
void lock_waits_for_other_thread() safe {
  std2::arc<shared> s(shared{});
  std2::thread t(hold, cpy s);
  s->held.wait();
  CHECK(s->total.try_lock().is_none());
  s->release.count_down();
  {
    auto guard = s->total.lock();
    CHECK_EQ(*guard, 77L);
  }
  t rel.join();
}

int main() safe {
  lock_and_read();
  write_through_guard();
  released_on_every_path();
  try_lock_guard_is_usable();
  owns_value();
  excludes_threads();
  try_lock_across_threads();
  lock_waits_for_other_thread();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
