// A timed wait with the longest timeout a duration can hold waits until it
// is notified; it does not time out at once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

struct shared_state {
  std2::mutex<bool> ready;
  std2::condition_variable cv;
};

void notifier(std2::arc<shared_state> state) safe {
  std2::this_thread::sleep_for(std2::chrono::milliseconds(50));
  {
    auto g = state->ready.lock();
    mut *g = true;
  }
  state->cv.notify_one();
}

int main() safe {
  std2::arc<shared_state> state(shared_state{ std2::mutex<bool>(false), std2::condition_variable() });
  std2::thread t(notifier, cpy state);

  auto start = std2::chrono::steady_clock::now();
  bool notified = false;
  {
    auto g = state->ready.lock();
    while (!*g)
      notified = mut g.wait_for(state->cv, std2::chrono::nanoseconds(0x7fffffffffffffffLL));
  }
  CHECK(notified);
  CHECK(std2::chrono::steady_clock::now() - start < std2::chrono::seconds(30));
  t rel.join();
  return 0;
}
