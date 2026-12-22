// std2::once_lock (get, set, get_or_init from many threads at once,
// get_mut, take), std2::lazy_lock (computed once, on first use, also as a
// const global) and std2::barrier (every thread waits for the rest, one
// leader per round, reusable).
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void once_lock_basics() safe {
  std2::once_lock<std2::string> o{};
  CHECK(o.get().is_none());
  CHECK(o.set(std2::string("first")).is_ok());
  CHECK(*o.get().or_panic() == std2::string_view("first"));
  // A second set gives its value back.
  std2::expected<(), std2::string> again = o.set(std2::string("second"));
  CHECK((rel again).err_or_panic() == std2::string_view("second"));
  // get_or_init doesn't call f once a value is set.
  CHECK(*o.get_or_init([]() safe -> std2::string { return std2::string("never"); }) ==
        std2::string_view("first"));
  // Through a mutable borrow, the value can change and be taken.
  mut *mut o.get_mut().or_panic() += "!";
  CHECK(*o.get().or_panic() == std2::string_view("first!"));
  CHECK(mut o.take().or_panic() == std2::string_view("first!"));
  CHECK(o.get().is_none());
  CHECK(*o.get_or_init([]() safe -> std2::string { return std2::string("after take"); }) ==
        std2::string_view("after take"));
}

// Many threads ask at once; f runs once, and they all see its value.
void once_lock_race() safe {
  std2::once_lock<int> o{};
  std2::atomic<int> calls(0);
  std2::atomic<int> agreed(0);
  auto ask = [lock = ^const o, c = ^const calls, a = ^const agreed]() safe {
    const int^ v = lock.get_or_init([c]() safe -> int { c->fetch_add(1); return 42; });
    if (*v == 42) a->fetch_add(1);
  };
  std2::thread::scope(cpy ask, cpy ask, cpy ask, cpy ask, cpy ask, cpy ask, cpy ask, cpy ask);
  CHECK_EQ(calls.load(), 1);
  CHECK_EQ(agreed.load(), 8);
}

int compute_global() safe { return 7; }

// A const global, read from safe code.
const std2::lazy_lock<int> global_value(compute_global);

void lazy() safe {
  std2::atomic<int> calls(0);
  std2::lazy_lock l([c = ^const calls]() safe -> std2::string {
    c->fetch_add(1);
    return std2::string("computed");
  });
  CHECK_EQ(calls.load(), 0);          // nothing until asked
  CHECK(*l.get() == std2::string_view("computed"));
  CHECK(*l == std2::string_view("computed"));
  CHECK_EQ(calls.load(), 1);

  // From several threads at once.
  std2::atomic<int> runs(0);
  std2::lazy_lock shared([r = ^const runs]() safe -> int { r->fetch_add(1); return 5; });
  auto use = [s = ^const shared]() safe { CHECK_EQ(*s.get(), 5); };
  std2::thread::scope(cpy use, cpy use, cpy use, cpy use);
  CHECK_EQ(runs.load(), 1);

  CHECK_EQ(*global_value.get(), 7);
}

void barriers() safe {
  // Four threads, three rounds: no thread starts a round before all have
  // finished the one before, and each round has one leader.
  std2::barrier b(4);
  std2::atomic<int> arrived(0);
  std2::atomic<int> leaders(0);
  std2::atomic<int> early(0);
  auto work = [b = ^const b, a = ^const arrived, l = ^const leaders, e = ^const early]() safe {
    for (int round = 1; round <= 3; ++round) {
      a->fetch_add(1);
      if (b.wait()) l->fetch_add(1);
      if (a->load() < 4 * round) e->fetch_add(1);
      b.wait();
    }
  };
  std2::thread::scope(cpy work, cpy work, cpy work, cpy work);
  CHECK_EQ(arrived.load(), 12);
  CHECK_EQ(leaders.load(), 3);
  CHECK_EQ(early.load(), 0);

  // A barrier of one, or of none, never waits.
  std2::barrier one(1);
  CHECK(one.wait());
  CHECK(one.wait());
  std2::barrier zero(0);
  CHECK(zero.wait());
}

int main() safe {
  once_lock_basics();
  once_lock_race();
  lazy();
  barriers();
  return 0;
}
