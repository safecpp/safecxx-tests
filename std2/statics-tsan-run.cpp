// The first uses of static locks by several threads at once: the parts that
// are allocated on first use are made once and seen by every thread.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -fsanitize=thread %s -lstdc++ -o %t
// RUN: env TSAN_OPTIONS=halt_on_error=1 %t | FileCheck %s

#feature on safety
#include <std2.h>

static const std2::mutex<std2::vector<int>> numbers{};
static const std2::shared_mutex<int> shared(0);
static const std2::lazy_lock<std2::string> lazy([]() safe { return std2::string("made once"); });
static const std2::once_lock<int> set_once{};
static const std2::once_flag once{};
static const std2::atomic<int> calls(0);

void work(int n) safe {
  for (int i = 0; i < 200; ++i) {
    { auto guard = numbers.lock(); mut (mut *guard).push_back(n); }
    { auto w = shared.lock(); mut *w += 1; }
    int length = (int)lazy.get()->size() + *set_once.get_or_init([]() safe { return 1; });
    if (length != 10) std2::panic("wrong value");
    std2::call_once(^const once, []() safe { calls.fetch_add(1); });
  }
}

int main() safe {
  std2::vector<std2::thread> threads{};
  for (int t = 0; t < 8; ++t) mut threads.push_back(std2::thread(&work, t));
  for (std2::thread t : rel threads) (rel t).join();
  std2::println("{} {} {}", (*numbers.lock()).size(), *shared.lock_shared(), calls.load());
  // CHECK: 1600 1600 1
  return 0;
}
