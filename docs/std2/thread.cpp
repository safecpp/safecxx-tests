// The examples of spec/std2-guide/thread.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: thread
void thread_construct() safe {
  arc<atomic<int>> total(atomic<int>(0));
  thread t([](arc<atomic<int>> sum, int n) safe { sum->fetch_add(n); }, cpy total, 5);
  (rel t).join();
  assert(total->load() == 5);
}

// example: ~thread
void thread_drop() safe {
  auto ch = channel<int>();
  sender<int> tx = rel ch.0;
  receiver<int> rx = rel ch.1;
  {
    thread t([tx = rel tx]() safe { tx.send(1).or_panic(); });
  }  // 't' is dropped here, and its thread runs on
  assert(rx.recv().or_panic() == 1);
}

// example: thread::join
void thread_join() safe {
  arc<atomic<bool>> done(atomic<bool>(false));
  thread t([d = cpy done]() safe { d->store(true); });
  (rel t).join();  // 't' can't be used after this
  assert(done->load());
}

// example: thread::hardware_concurrency
void thread_hardware_concurrency() safe {
  assert(thread::hardware_concurrency() >= 1);
}

// example: thread::spawn
void thread_spawn() safe {
  join_handle<int> h = thread::spawn([](int n) safe {
    int sum = 0;
    for (int i : views::iota(1, n + 1))
      sum += i;
    return sum;
  }, 100);
  int sum = (rel h).join();
  assert(sum == 5050);
}

// example: join_handle::join
void join_handle_join() safe {
  auto h = thread::spawn([](string_view text) safe { return parse<int>(text); },
                         string_view("12x"));
  expected<int, parse_error> result = (rel h).join();
  assert(result.is_err());
}

// example: thread::scope
void thread_scope() safe {
  vector<int> v = {3, 1, 4, 1, 5};
  int sum = 0;
  int largest = 0;
  thread::scope(
    [r = ^mut sum, s = v.slice()]() mutable safe {
      for (const int^ x : s) *r += *x;
    },
    [r = ^mut largest, s = v.slice()]() mutable safe {
      for (const int^ x : s) if (*x > *r) *r = *x;
    });
  assert(sum == 14 && largest == 5);
}

// example: thread::scope_each
void thread_scope_each() safe {
  vector<int> v = {1, 2, 3};
  thread::scope_each(mut v.iter(), [](int^ x) safe { *x *= 10; });
  assert((v == vector<int>{10, 20, 30}));
}

// example: this_thread::sleep_for
void sleep_a_little() safe {
  auto start = chrono::steady_clock::now();
  this_thread::sleep_for(chrono::milliseconds(2));
  assert(chrono::steady_clock::now() - start >= chrono::milliseconds(2));
}

// example: this_thread::yield
void yield_to_others() safe {
  arc<atomic<bool>> ready(atomic<bool>(false));
  thread t([r = cpy ready]() safe { r->store(true); });
  while (!ready->load())
    this_thread::yield();
  (rel t).join();
  assert(ready->load());
}
// end

int main() {
  thread_construct(); thread_drop(); thread_join(); thread_hardware_concurrency();
  thread_spawn(); join_handle_join(); thread_scope(); thread_scope_each();
  sleep_a_little(); yield_to_others();
}
