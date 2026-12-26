// What a safe coroutine requires of its promise and its awaiters: the calls
// the compiler makes for co_yield, co_await and co_return are checked as the
// calls they are.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#include <coroutine>
#include <exception>

#feature on safety

// A task with a promise written by hand.
struct task {
  struct promise_type {
    int result = 0;

    // Its precondition, that the promise is a coroutine's, holds for the
    // compiler's call, so it needn't be safe.
    task get_return_object() {
      return task(std::coroutine_handle<promise_type>::from_promise(*this));
    }
    std::suspend_always initial_suspend() safe { return {}; }
    std::suspend_always final_suspend() noexcept safe { return {}; }
    void return_value(int x) safe { result = x; }
    void unhandled_exception() safe { std::terminate(); }
  };

  std::coroutine_handle<promise_type> handle;
  explicit task(std::coroutine_handle<promise_type> h) safe : handle(h) {}
  task(const task&) = delete;
  ~task() safe { unsafe { handle.destroy(); } }
};

struct ready {
  int value;
  bool await_ready() safe { return true; }
  void await_suspend(std::coroutine_handle<>) safe {}
  int await_resume() safe { return value; }
};

// The awaiter's functions can take a borrow of it.
struct ready_self {
  int value;
  bool await_ready(const self^) safe { return true; }
  bool await_suspend(self^, std::coroutine_handle<> h) safe {
    void* p = h.address();
    return p != nullptr;
  }
  int await_resume(self^) safe { self->value += 1; return self->value; }
};

task good() safe {
  int x = co_await ready{1};
  x += co_await ready_self{2};
  co_await std::suspend_always();
  if (x == 0) co_return 1;
  co_return x + co_await ready{3};
}

task falls_off(bool b) safe {
  if (b) co_return 1;
} // expected-error {{coroutine 'falls_off' can reach its end without 'co_return', which is undefined because its promise type}}

// Functions that aren't safe.

struct unsafe_awaiter {
  bool await_ready() { return true; } // expected-note {{declared here}}
  void await_suspend(std::coroutine_handle<>) {} // expected-note {{declared here}}
  int await_resume() { return 1; } // expected-note {{declared here}}
};

task awaits_unsafe() safe {
  co_await unsafe_awaiter(); // expected-error {{calling 'await_ready', which is not 'safe'}} expected-error {{calling 'await_suspend', which is not 'safe'}} expected-error {{calling 'await_resume', which is not 'safe'}} expected-note {{unsafe}}
  unsafe { co_await unsafe_awaiter(); }
  co_return 1;
}

// A handle that await_suspend returns is resumed, and nothing says that the
// coroutine still exists.
struct transfer {
  std::coroutine_handle<> next;
  bool await_ready() safe { return false; }
  std::coroutine_handle<> await_suspend(std::coroutine_handle<>) safe { return next; }
  void await_resume() safe {}
};

task transfers() safe {
  co_await transfer{}; // expected-error {{resuming the coroutine that 'await_suspend' returns a handle to, which may have been destroyed, is unsafe in a safe context}} expected-note {{unsafe}}
  co_return 1;
}

// Using a handle is unsafe; having one isn't.
void handles(std::coroutine_handle<> h) safe {
  std::coroutine_handle<> copy = h;
  h.resume(); // expected-error {{calling 'resume', which is not 'safe'}} expected-note {{unsafe}}
  h.destroy(); // expected-error {{calling 'destroy', which is not 'safe'}} expected-note {{unsafe}}
  (void)h.done(); // expected-error {{calling 'done', which is not 'safe'}} expected-note {{unsafe}}
}

// The object a coroutine is called on may be gone before it is.
struct object {
  int m = 1;
  task member() safe { co_return m; } // expected-error {{a safe coroutine can't be a member function that uses 'this'}}
  task explicit_self(self) safe { co_return self.m; }
  static task no_object() safe { co_return 1; }
};

void lambdas(int k) safe {
  auto captures = [k]() safe -> task { co_return k; }; // expected-error {{a safe coroutine can't be a lambda with captures}}
  auto parameter = [](int k) safe -> task { co_return k; };
}

// A reference parameter refers to an object of the caller's.
task reference(const int& r) safe { co_return 1; } // expected-error {{using a legacy reference is unsafe in a safe context}}

// A coroutine that isn't safe is C++'s own.
task legacy(const int& r) { co_return r; }
