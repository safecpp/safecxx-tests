// std2::thread: a function with no arguments and with several, arguments
// that own values (relocated into the thread and dropped there once), join,
// a thread that is dropped without join and keeps running, and lambdas,
// whose captures move into the thread as the arguments do.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

// A function with no parameters can only report through a global, and a
// mutable global is named inside unsafe blocks.
std::atomic<int> plain_runs{0};

void plain() safe { unsafe { mut plain_runs.fetch_add(1); } }

int plain_count() safe { unsafe { return plain_runs.load(); } }

void no_arguments() safe {
  std2::thread t(plain);
  t rel.join();
  CHECK_EQ(plain_count(), 1);
  std2::thread again(plain);
  again rel.join();
  CHECK_EQ(plain_count(), 2);
}

void sum(std2::arc<std2::atomic<long>> out, int a, long b, bool c) safe {
  out->store(a + b + (c ? 100 : 0));
}

void several_arguments() safe {
  std2::arc<std2::atomic<long>> out(std2::atomic<long>(0));
  std2::thread t(sum, cpy out, 1, 20L, true);
  t rel.join();
  CHECK_EQ(out->load(), 121L);
}

void measure(std2::arc<std2::atomic<long>> out, std2::string text, std2::box<int> extra) safe {
  out->store(static_cast<long>(text.size()) + *extra);
}

// Owned arguments move into the thread.
void owning_arguments() safe {
  std2::arc<std2::atomic<long>> out(std2::atomic<long>(0));
  std2::string text("twelve chars");
  std2::thread t(measure, cpy out, rel text, std2::box<int>(30));
  t rel.join();
  CHECK_EQ(out->load(), 42L);
}

void keep(std2::arc<std2::atomic<int>> out, unit::counted c) safe {
  out->store(c.value);
}

// A value given to a thread is dropped once, by that thread.
void argument_dropped_once() safe {
  std2::arc<std2::atomic<int>> out(std2::atomic<int>(0));
  CHECK_EQ(unit::live(), 0);
  std2::thread t(keep, cpy out, unit::counted(7));
  t rel.join();
  CHECK_EQ(out->load(), 7);
  CHECK_EQ(unit::live(), 0);
}

struct signals {
  std2::latch may_finish;
  std2::latch finished;
  signals() safe : may_finish(1), finished(1) { }
};

void wait_for_signal(std2::arc<signals> s) safe {
  s->may_finish.wait();
  s->finished.count_down();
}

// Dropping a thread object without join lets the thread run on.
void dropped_without_join() safe {
  std2::arc<signals> s(signals{});
  {
    std2::thread t(wait_for_signal, cpy s);
  }
  CHECK(!s->finished.try_wait());
  s->may_finish.count_down();
  s->finished.wait();
  // Wait for the thread to let go of its arc, so that the state is freed
  // before the program ends.
  while (s.strong_count() != 1) std2::this_thread::yield();
}

void count_to(std2::arc<std2::atomic<int>> out, int n) safe {
  for (int i = 0; i < n; ++i) out->fetch_add(1);
}

void many_threads() safe {
  std2::arc<std2::atomic<int>> out(std2::atomic<int>(0));
  std2::thread a(count_to, cpy out, 1000);
  std2::thread b(count_to, cpy out, 1000);
  std2::thread c(count_to, cpy out, 1000);
  std2::thread d(count_to, cpy out, 1000);
  a rel.join();
  b rel.join();
  c rel.join();
  d rel.join();
  CHECK_EQ(out->load(), 4000);
  CHECK_EQ(out.strong_count(), 1u);
}

void lambdas() safe {
  std2::arc<std2::atomic<int>> out(std2::atomic<int>(0));
  std2::arc<std2::atomic<int>> mine = cpy out;
  std2::thread t([mine = rel mine]() safe { mine->fetch_add(5); });
  t rel.join();
  CHECK_EQ(out->load(), 5);
  CHECK_EQ(out.strong_count(), 1u);

  std2::thread with_arguments([](std2::arc<std2::atomic<int>> o, int n) safe {
    o->fetch_add(n);
  }, cpy out, 10);
  with_arguments rel.join();
  CHECK_EQ(out->load(), 15);

  // A captured value is dropped once, by the thread.
  std2::thread captured([c = unit::counted(3), o = cpy out]() safe {
    o->fetch_add(c.value);
  });
  captured rel.join();
  CHECK_EQ(out->load(), 18);
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  no_arguments();
  lambdas();
  several_arguments();
  owning_arguments();
  argument_dropped_once();
  dropped_without_join();
  many_threads();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
