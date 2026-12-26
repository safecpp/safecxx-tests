// The borrow checker follows a coroutine from its call until its frame is
// destroyed, which can happen at any suspension: what it borrows must outlive
// the object it returned, and its own variables may be borrowed across a
// suspension but not by what it gives to its caller.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using std2::generator;

// Parameters.

generator<int> elided(const int^ p) safe { co_yield *p; }
auto named/(a)(const int^/a p) safe -> generator<int>/a { co_yield *p; }
auto by_item/(a)(const int^/a p) safe -> generator<const int^/a>/a { co_yield p; }
auto outlives/(a, b where b : a)(const int^/b p) safe -> generator<int>/a { co_yield *p; }
auto is_static(const int^/static p) safe -> generator<int>/static { co_yield *p; }

auto lost(const int^ p) safe -> generator<int>/static { co_yield *p; } // expected-error {{the coroutine keeps parameter 'p' until it is destroyed, but the lifetime of 'p' doesn't outlive a lifetime of the type it returns}}
auto wrong/(a, b)(const int^/a p, const int^/b q) safe -> generator<int>/a { // expected-error {{the coroutine keeps parameter 'q' until it is destroyed, but /b doesn't outlive a lifetime of the type it returns}}
  co_yield *p;
}
// Although the coroutine doesn't use it: it destroys it.
auto unused(const int^ p) safe -> generator<int>/static { co_yield 1; } // expected-error {{the coroutine keeps parameter 'p'}}
struct holder/(a) { const int^/a p; };
auto in_class/(a)(holder/a h) safe -> generator<int>/static { co_yield *h.p; } // expected-error {{the coroutine keeps parameter 'h' until it is destroyed, but /a doesn't outlive}}

// The caller.

void caller_writes() safe {
  int x = 1;
  auto g = elided(^const x); // expected-note {{shared borrow of 'x' created here}}
  mut g.next();
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  mut g.next(); // expected-note {{borrow later used here, through 'g'}}
}

// Dropping the generator resumes nothing, but destroys what the coroutine
// holds, which may use the borrow.
void caller_scope() safe {
  std2::vector<generator<int>> all{};
  {
    int x = 1;
    mut all.push_back(elided(^const x)); // expected-note {{shared borrow of 'x' created here}}
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
} // expected-note {{borrow later used here, through 'all'}}

const int^ keeps_item(const int^ p) safe {
  auto g = by_item(p);
  // The item borrows what the coroutine does, not the generator.
  return (mut g.next()).or_panic();
}

// The coroutine's own variables.

auto across() safe -> generator<int>/static {
  int x = 1;
  int^ p = ^x;
  co_yield *p;
  *p = 2;
  co_yield x;
}

auto conflict() safe -> generator<int>/static {
  int x = 1;
  const int^ p = ^const x; // expected-note {{shared borrow of 'x' created here}}
  co_yield *p;
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  co_yield *p; // expected-note {{borrow later used here, through 'p'}}
}

auto gives_local() safe -> generator<const int^/static>/static { // expected-note {{borrow later used here, through '__promise'}}
  int x = 1;
  co_yield ^const x; // expected-note {{shared borrow of 'x' created here}}
} // expected-error {{'x' goes out of scope while it is still borrowed}}

// The variable lives forever unless the coroutine is destroyed.
auto gives_local_forever() safe -> generator<const int^/static>/static {
  int x = 1;
  while (true) {
    co_yield ^const x; // expected-note {{shared borrow of 'x' created here}} expected-error {{'x' goes out of scope while it is still borrowed}} expected-note {{borrow later used here, through '__promise'}} expected-note {{the coroutine is suspended here, and its variables end if it is destroyed instead of resumed}}
  }
}

auto gives_parameter(int x) safe -> generator<const int^/static>/static {
  co_yield ^const x; // expected-note {{shared borrow of 'x' created here}}
} // expected-error {{'x' goes out of scope while it is still borrowed}}

// Initialization.

auto uninitialized() safe -> generator<int>/static {
  int x; // expected-note {{'x' declared here}}
  co_yield x; // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}

auto relocated(std2::string s) safe -> generator<std2::string>/static {
  co_yield rel s; // expected-note {{'s' relocated here}}
  co_yield rel s; // expected-error {{cannot use 's' of type 'std2::string' (aka 'basic_string<char>') after it was relocated}}
}

// An instantiation is checked with its own argument. A borrow that the items
// hold keeps the parameter alive too.
template<class T>
auto once(T x) safe -> generator<T>/static { co_yield rel x; }
template<class T>
auto drops(T x) safe -> generator<int>/static { co_yield 1; } // expected-error {{the coroutine keeps parameter 'x'}}
void instantiate(int i) safe {
  once(i);
  once(^const i);
  drops(i);
  drops(^const i); // expected-note {{in instantiation of function template specialization}}
}

// A temporary of the expression that suspends lives across the suspension.
struct lock/(a) {
  int^/a p;
  ~lock() safe {}
};
struct wait_on/(a) {
  int^/a p;
  bool await_ready() safe { return false; }
  void await_suspend(std::coroutine_handle<>) safe {}
  int await_resume(self^) safe { return *self->p; }
};
struct job {
  struct promise_type {
    job get_return_object() { return {}; }
    std::suspend_always initial_suspend() safe { return {}; }
    std::suspend_always final_suspend() noexcept safe { return {}; }
    void return_void() safe {}
    void unhandled_exception() safe { std::terminate(); }
  };
};
job awaits() safe {
  int x = 1;
  int y = co_await wait_on{^x};
  x = 2;
  wait_on w{^x}; // expected-note {{mutable borrow of 'x' created here}}
  y = co_await w;
  y += x; // expected-error {{cannot read 'x' while it is mutably borrowed}}
  co_await w; // expected-note {{borrow later used here, through 'w'}}
}

// The promise's constructor is given the parameters.
struct observed {
  struct promise_type {
    int n;
    promise_type(const int^ p) safe : n(*p) {}
    observed get_return_object() { return {}; }
    std::suspend_always initial_suspend() safe { return {}; }
    std::suspend_always final_suspend() noexcept safe { return {}; }
    void return_void() safe {}
    void unhandled_exception() safe { std::terminate(); }
  };
};
observed sees(const int^/static p) safe { co_return; }

// A generator yields and doesn't wait.
auto waits() safe -> generator<int>/static {
  co_await std::suspend_always(); // expected-error {{call to deleted member function 'await_transform'}} expected-note {{implicitly required by 'co_await' here}} expected-note@std2/generator.h:* {{explicitly deleted}}
}

// A parameter that is a lambda holds what the lambda captured.
template<class F>
auto calls(F f) safe -> generator<int>/static { co_yield f(); } // expected-error 2 {{the coroutine keeps parameter 'f'}}
void lambdas() safe {
  int x = 1;
  const int^ p = ^const x;
  calls([x]() safe { return x; });
  calls([p]() safe { return *p; }); // expected-note {{in instantiation of function template specialization}}
  calls([&x]() safe { return x; }); // expected-note {{in instantiation of function template specialization}}
}
