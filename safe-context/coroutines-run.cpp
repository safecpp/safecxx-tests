// A safe coroutine with a promise written by hand, suspended in the middle of
// expressions: in the arms of a match and of '?:', to the right of '&&', and
// while temporaries of the same expression are alive. It is destroyed after
// each number of resumptions, and what it holds is destroyed exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t
// RUN: %safecxx -std=c++20 -g -O2 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t.opt
// RUN: %t.opt

#include <coroutine>
#include <cstdio>
#include <exception>

#include "../std2/unit/Inputs/check.h"

#feature on safety

using unit::counted;
using unit::live;

class job {
public:
  struct promise_type {
    int seen = 0;
    int result = -1;
    promise_type() safe {}
    // Given the parameters where they fit.
    promise_type(const int^ first, const bool^ b) safe : seen(*first + *b) {}

    job get_return_object() {
      return job(std::coroutine_handle<promise_type>::from_promise(*this));
    }
    std::suspend_always initial_suspend() safe { return {}; }
    std::suspend_always final_suspend() noexcept safe { return {}; }
    void return_value(int x) safe { result = x; }
    void unhandled_exception() safe { std::terminate(); }
  };

  ~job() safe { unsafe { handle_.destroy(); } }
  job(const job&) = delete;

  // Whether the coroutine has more to do.
  bool step(self^) safe {
    unsafe {
      if (self->handle_.done()) return false;
      self->handle_.resume();
      return !self->handle_.done();
    }
  }
  int result(const self^) safe { unsafe { return self->handle_.promise().result; } }
  int seen(const self^) safe { unsafe { return self->handle_.promise().seen; } }

private:
  std::coroutine_handle<promise_type> handle_;
  explicit job(std::coroutine_handle<promise_type> h) safe : handle_(h) {}
};

// Suspends, then gives a value it owns.
struct later {
  counted c;
  bool await_ready() safe { return false; }
  void await_suspend(std::coroutine_handle<>) safe {}
  counted await_resume() safe { return cpy c; }
};
struct flag {
  bool b;
  bool await_ready() safe { return !b; }
  bool await_suspend(std::coroutine_handle<>) safe { return true; }
  bool await_resume() safe { return b; }
};

int sum(counted a, counted b) safe { return a.value + b.value; }

job arms(std2::optional<counted> o) safe {
  counted fallback(50);
  int n = match (rel o) -> int {
    .some(rel c) => sum(rel c, co_await later{counted(1)});
    .none => (co_await later{counted(2)}).value;
  };
  co_return n + fallback.value;
}

job conditional(int first, bool b) safe {
  counted kept(first);
  counted c = b ? co_await later{counted(3)} : rel kept;
  bool both = b && co_await flag{true} && co_await flag{false};
  int n = c.value + (both ? 1000 : 0);
  // The first argument waits for the second.
  n += sum(counted(4), co_await later{counted(5)});
  co_return n;
}

job loop(std2::vector<counted> v) safe {
  int n = 0;
  for (counted c : rel v) {
    if (c.value == 2) continue;
    if (c.value == 4) break;
    n += sum(rel c, co_await later{counted(10)});
  }
  co_return n;
}

std2::vector<counted> up_to(int n) safe {
  std2::vector<counted> v{};
  for (int i = 0; i <= n; ++i) mut v.push_back(counted(i));
  return rel v;
}

job start(int which) safe {
  if (which == 0) return arms(.some(counted(7)));
  if (which == 1) return arms(.none);
  if (which == 2) return conditional(8, true);
  if (which == 3) return conditional(8, false);
  return loop(up_to(5));
}

int main() safe {
  const int results[5] = {58, 52, 12, 17, 34};
  for (int which = 0; which < 5; ++which) {
    for (int steps = 0; steps < 6; ++steps) {
      {
        auto j = start(which);
        for (int i = 0; i < steps; ++i) (void)mut j.step();
      }
      CHECK_EQ(live(), 0);
    }
    auto j = start(which);
    CHECK_EQ(j.seen(), which == 2 ? 9 : which == 3 ? 8 : 0);
    while (mut j.step()) {}
    CHECK_EQ(j.result(), results[which]);
  }
  CHECK_EQ(live(), 0);
}
