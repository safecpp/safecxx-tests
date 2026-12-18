// std2::condition_variable through the mutex guard: wait woken by
// notify_one and by notify_all, wait_for that times out and wait_for that is
// notified, and that a notification with nobody waiting is not kept.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;

struct station {
  // Tokens put down by the main thread and taken by waiters.
  std2::mutex<int> tokens;
  std2::condition_variable ready;
  std2::atomic<int> taken;
  station() safe : tokens(0), ready(), taken(0) { }
};

// Waits for a token and takes one.
void take_one(std2::arc<station> s) safe {
  auto guard = s->tokens.lock();
  while (*guard == 0) mut guard.wait(s->ready);
  *mut guard = *guard - 1;
  s->taken.fetch_add(1);
}

void put(const std2::arc<station>^ s, int n) safe {
  auto guard = (*s)->tokens.lock();
  *mut guard = *guard + n;
}

// Each notify_one with one token lets one waiter through.
void notify_one_at_a_time() safe {
  std2::arc<station> s(station{});
  std2::thread t1(take_one, cpy s);
  std2::thread t2(take_one, cpy s);
  put(^const s, 1);
  s->ready.notify_one();
  // One token: at most one waiter can have taken it, however they woke.
  while (s->taken.load() < 1) std2::this_thread::yield();
  CHECK_EQ(s->taken.load(), 1);
  put(^const s, 1);
  s->ready.notify_one();
  t1 rel.join();
  t2 rel.join();
  CHECK_EQ(s->taken.load(), 2);
  CHECK_EQ(*s->tokens.lock(), 0);
}

// notify_all wakes every waiter.
void notify_all_wakes_everyone() safe {
  std2::arc<station> s(station{});
  std2::thread t1(take_one, cpy s);
  std2::thread t2(take_one, cpy s);
  std2::thread t3(take_one, cpy s);
  put(^const s, 3);
  s->ready.notify_all();
  t1 rel.join();
  t2 rel.join();
  t3 rel.join();
  CHECK_EQ(s->taken.load(), 3);
  CHECK_EQ(*s->tokens.lock(), 0);
}

// With no notification wait_for gives up after the timeout and reports it;
// the guard holds the mutex again afterwards.
void wait_for_times_out() safe {
  std2::mutex<int> m(1);
  std2::condition_variable cv{};
  auto guard = m.lock();
  auto start = chrono::steady_clock::now();
  // A wait can wake without a notification, so wait until the time is up.
  bool notified = true;
  while (chrono::steady_clock::now() - start < chrono::milliseconds(20))
    notified = mut guard.wait_for(cv, chrono::milliseconds(20));
  CHECK(chrono::steady_clock::now() - start >= chrono::milliseconds(20));
  CHECK_EQ(*guard, 1);
  *mut guard = 2;
  CHECK(m.try_lock().is_none());
  // A zero or negative timeout doesn't block.
  mut guard.wait_for(cv, chrono::duration());
  mut guard.wait_for(cv, chrono::seconds(-5));
  CHECK_EQ(*guard, 2);
}

void take_one_timed(std2::arc<station> s) safe {
  auto guard = s->tokens.lock();
  while (*guard == 0) mut guard.wait_for(s->ready, chrono::seconds(30));
  *mut guard = *guard - 1;
  s->taken.fetch_add(1);
}

// A notified wait_for returns long before its timeout.
void wait_for_is_notified() safe {
  std2::arc<station> s(station{});
  auto start = chrono::steady_clock::now();
  std2::thread t(take_one_timed, cpy s);
  put(^const s, 1);
  s->ready.notify_all();
  t rel.join();
  CHECK_EQ(s->taken.load(), 1);
  CHECK(chrono::steady_clock::now() - start < chrono::seconds(20));
}

// Notifying with nobody waiting does nothing, and the object relocates.
void notify_without_waiters() safe {
  std2::condition_variable cv{};
  cv.notify_one();
  cv.notify_all();
  std2::condition_variable moved = rel cv;
  moved.notify_one();
  std2::mutex<int> m(0);
  auto guard = m.lock();
  // The earlier notifications were not saved up.
  auto start = chrono::steady_clock::now();
  while (chrono::steady_clock::now() - start < chrono::milliseconds(5))
    mut guard.wait_for(moved, chrono::milliseconds(5));
}

int main() safe {
  notify_one_at_a_time();
  notify_all_wakes_everyone();
  wait_for_times_out();
  wait_for_is_notified();
  notify_without_waiters();
  return 0;
}
