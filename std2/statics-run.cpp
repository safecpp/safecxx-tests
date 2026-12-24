// Constants with static or thread storage duration stay usable for as long as
// anything can name them: before main, while the program exits, and in the
// destructors that run when a thread ends.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=check_initialization_order=1:strict_init_order=1:detect_stack_use_after_return=1 %t | FileCheck %s
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t && %t | FileCheck %s

#include <cstdio>
#include <cstdlib>

#feature on safety
#include <std2.h>

// Declared before everything it uses, so that it is initialized first and
// destroyed last.
int use_everything() safe;
void at_exit() safe;
struct first_and_last {
  int n;
  first_and_last() safe : n(use_everything()) { }
  ~first_and_last() safe { at_exit(); }
};
#feature off safety
static first_and_last runs_first;
#feature on safety

static const std2::lazy_lock<std2::string> lazy([]() safe {
  return std2::string("a lazily made text that is on the heap");
});
static const std2::once_lock<std2::vector<int>> set_once{};
static const std2::mutex<std2::vector<int>> numbers{};
static const std2::shared_mutex<int> shared(3);
static const std2::atomic<int> count(0);
static const std2::string_view view = "text";
static const std2::u16string_view wide = u"wide";
static const [std2::string_view; 2] views { "one", "three" };
static const std2::chrono::duration limit = std2::chrono::seconds(2);
static const std2::pair<int, std2::string_view> entry(4, "four");
static const std2::string empty{};
static const std2::map<int, int> no_entries{};

int use_everything() safe {
  { auto guard = numbers.lock(); mut (mut *guard).push_back(count.fetch_add(1)); }
  if (set_once.get().is_none()) { auto r = set_once.set(std2::vector<int>{1, 2, 3}); }
  return (int)lazy.get()->size() + (int)view.size() + (int)wide.size() + (int)views[1].size() +
         (int)limit.to_seconds() + entry.first + (int)entry.second.size() + *shared.lock_shared() +
         (int)empty.size() + (int)no_entries.size() + (int)set_once.get().or_panic()->size();
}

// Held in a function, so made at the first call and never destroyed; what a
// borrow kept by the variable refers to isn't either.
const std2::string^/static in_function() safe {
  static const std2::string made("a text made at the first call, on the heap");
  return ^const made;
}
struct noisy {
  int n;
  explicit noisy(int i) safe : n(i) { }
  ~noisy() safe { std2::println("destroyed"); }
};
const noisy^/static temporary() safe {
  static const noisy^/static const kept = ^const noisy(9);
  return kept;
}

void at_exit() safe {
  std2::println("exit {} {} {}", use_everything(), in_function()->size(), temporary()->n);
}

// Locks and a local_key used by the destructor of a thread_local object that
// is destroyed after every other one of the thread.
struct late {
  std2::cell<bool> used;
  late() safe : used(false) { }
  ~late() safe;
};
thread_local const std2::local_key<std2::cell<int>> depth([]() safe { return std2::cell<int>(1); });
[[clang::always_destroy]] thread_local const late destroyed_last{};
late::~late() safe {
  if (!used.get()) return;
  std2::println("thread end {}", use_everything() > 0);
}

// More locks at a time than the list of held locks has room for in itself.
template<int N>
int nested() safe {
  static const std2::mutex<int> lock(1);
  auto guard = lock.lock();
  if constexpr (N == 0) return *guard;
  else return *guard + nested<N - 1>();
}

int main() safe {
  std2::println("start {}", (*numbers.lock()).size());
  // CHECK: start 1
  std2::println("{} {}", in_function()->size(), temporary()->n);
  // CHECK-NEXT: 42 9
  std2::thread([]() safe {
    unsafe { destroyed_last.used.set(true); }
    depth.with([](const std2::cell<int>^ c) safe { c.set(c.get() + 1); });
    std2::println("thread {} {}", nested<40>(), nested<20>());
  }).join();
  // CHECK-NEXT: thread 41 21
  // CHECK-NEXT: thread end true
  std2::println("main ends");
  // CHECK-NEXT: main ends
  return 0;
}
// CHECK-NEXT: exit {{[0-9]+}} 42 9
// CHECK-NOT: destroyed
