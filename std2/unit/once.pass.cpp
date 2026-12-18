// std2::once_flag with call_once, and std2::latch: one initialization
// however many calls and threads, done(), count_down, try_wait and wait.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void bump(const std2::atomic<int>^ runs) safe { runs.fetch_add(1); }

void once_on_one_thread() safe {
  std2::once_flag flag{};
  std2::atomic<int> runs(0);
  const std2::atomic<int>^ r = ^const runs;
  CHECK(!flag.done());
  std2::call_once(flag, [r]() safe { bump(r); });
  CHECK(flag.done());
  CHECK_EQ(runs.load(), 1);
  // Later calls, with any callable, do nothing.
  std2::call_once(flag, [r]() safe { bump(r); });
  std2::call_once(flag, [r]() safe { r.fetch_add(100); });
  CHECK_EQ(runs.load(), 1);
  CHECK(flag.done());
}

// Flags are independent, and a flag relocates with its state.
void flags_are_independent() safe {
  std2::once_flag a{};
  std2::once_flag b{};
  std2::atomic<int> runs(0);
  const std2::atomic<int>^ r = ^const runs;
  std2::call_once(a, [r]() safe { bump(r); });
  CHECK(a.done());
  CHECK(!b.done());
  std2::call_once(b, [r]() safe { bump(r); });
  CHECK_EQ(runs.load(), 2);
  std2::once_flag moved = rel a;
  CHECK(moved.done());
  std2::call_once(moved, [r]() safe { bump(r); });
  CHECK_EQ(runs.load(), 2);
}

struct shared {
  std2::once_flag flag;
  std2::atomic<int> runs;
  std2::atomic<int> seen;
  std2::latch start;
  std2::latch finished;
  shared() safe : flag(), runs(0), seen(0), start(1), finished(4) { }
};

void racer(std2::arc<shared> s) safe {
  s->start.wait();
  const shared^ r = ^const *s;
  std2::call_once(s->flag, [r]() safe { r->runs.fetch_add(1); });
  // Whoever ran it, it is complete by the time call_once returns.
  if (s->flag.done()) s->seen.fetch_add(1);
  s->finished.count_down();
}

void once_across_threads() safe {
  std2::arc<shared> s(shared{});
  std2::thread t1(racer, cpy s);
  std2::thread t2(racer, cpy s);
  std2::thread t3(racer, cpy s);
  std2::thread t4(racer, cpy s);
  CHECK(!s->finished.try_wait());
  s->start.count_down();
  s->finished.wait();
  CHECK(s->finished.try_wait());
  t1 rel.join();
  t2 rel.join();
  t3 rel.join();
  t4 rel.join();
  CHECK_EQ(s->runs.load(), 1);
  CHECK_EQ(s->seen.load(), 4);
}

void latch_counts() safe {
  std2::latch zero(0);
  CHECK(zero.try_wait());
  zero.wait();
  zero.count_down(0);

  std2::latch l(3);
  CHECK(!l.try_wait());
  l.count_down();
  CHECK(!l.try_wait());
  l.count_down(2);
  CHECK(l.try_wait());
  l.wait();
  l.wait();

  std2::latch moved = rel l;
  CHECK(moved.try_wait());
  std2::latch all(5);
  all.count_down(5);
  CHECK(all.try_wait());
}

struct gate {
  std2::latch done;
  std2::atomic<int> work;
  gate() safe : done(3), work(0) { }
};

void worker(std2::arc<gate> g, int amount) safe {
  g->work.fetch_add(amount);
  g->done.count_down();
}

void wait_then_all(std2::arc<gate> g, std2::arc<std2::atomic<int>> result) safe {
  g->done.wait();
  result->store(g->work.load());
}

// wait returns only after every count_down, on each waiting thread.
void latch_across_threads() safe {
  std2::arc<gate> g(gate{});
  std2::arc<std2::atomic<int>> r1(std2::atomic<int>(-1));
  std2::arc<std2::atomic<int>> r2(std2::atomic<int>(-1));
  std2::thread waiter1(wait_then_all, cpy g, cpy r1);
  std2::thread waiter2(wait_then_all, cpy g, cpy r2);
  std2::thread a(worker, cpy g, 1);
  std2::thread b(worker, cpy g, 10);
  std2::thread c(worker, cpy g, 100);
  g->done.wait();
  CHECK_EQ(g->work.load(), 111);
  waiter1 rel.join();
  waiter2 rel.join();
  a rel.join();
  b rel.join();
  c rel.join();
  CHECK_EQ(r1->load(), 111);
  CHECK_EQ(r2->load(), 111);
}

int main() safe {
  once_on_one_thread();
  flags_are_independent();
  once_across_threads();
  latch_counts();
  latch_across_threads();
  return 0;
}
