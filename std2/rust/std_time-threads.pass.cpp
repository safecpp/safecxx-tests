// Translated from rust-lang/rust library/std/tests/time.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// The one threaded test of that file, instant_monotonic_concurrent; see
// std_time.pass.cpp for the rest. The closure given to thread::spawn is the
// function `worker`, and each thread reads the clock 50,000 times where the
// original reads it 5,000,000 times (1,000 under Miri).
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;

void worker() safe {
  auto old = chrono::steady_clock::now();
  int count = 50000;
  for (int i = 0; i < count; ++i) {
    auto now = chrono::steady_clock::now();
    CHECK(now >= old);
    old = now;
  }
}

void instant_monotonic_concurrent() safe {
  std2::thread t0(worker);
  std2::thread t1(worker);
  std2::thread t2(worker);
  std2::thread t3(worker);
  std2::thread t4(worker);
  std2::thread t5(worker);
  std2::thread t6(worker);
  std2::thread t7(worker);
  t0 rel.join();
  t1 rel.join();
  t2 rel.join();
  t3 rel.join();
  t4 rel.join();
  t5 rel.join();
  t6 rel.join();
  t7 rel.join();
}

int main() safe {
  instant_monotonic_concurrent();
  return 0;
}
