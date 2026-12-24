// What std2::function rejects: a callable that borrows a local variable, one
// that keeps a borrowed argument, one that isn't safe to call, one that
// changes its captures for a const signature, one that isn't send for a
// send_function, copying it, and signatures it has no form for.
// REQUIRES: safecxx, safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using std2::function;
using std2::send_function;
using std2::string;
using std2::string_view;
using std2::vector;

void borrows_local() safe {
  int n = 0;
  function<int() const> f = [p = ^const n]() safe { return *p; };
  int q = f();
} // expected-error {{'n' goes out of scope while it is still borrowed}}

void borrows_local_mut() safe {
  vector<int> v{};
  function<void()> f = [p = ^v]() mutable safe { mut p->push_back(1); };
} // expected-error {{cannot drop 'v' while it is mutably borrowed}}

function<int()> borrows_parameter/(a)(const int^/a n) safe {
  return function<int()>([n]() safe { return *n; }); // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}

// The argument is only borrowed for the call.
void keeps_argument() safe {
  function<void(const string^)> f =
      [v = vector<const string^/static>{}](const string^ s) mutable safe {
        mut v.push_back(s); // expected-error {{the lifetime of 's' must outlive /static}}
      };
}

// The same through a class whose lifetimes are open.
template<class T+>
struct keeper {
  vector<T> kept;
  void operator()(self^, T x) safe { mut self->kept.push_back(x); }
};

void keeps_argument_in_class() safe {
  function<void(const string^)> f(keeper<const string^>{vector<const string^>{}});
  // expected-error@std2/core.h:* {{the lifetime of 'args' must outlive /static}}
  // expected-error@std2/core.h:* {{the lifetime of 'args' must outlive the lifetime of 'f'}}
}

void not_safe() safe {
  function<void()> f = []() { }; // expected-error {{no viable conversion}}
}

void changes_captures() safe {
  function<int() const> f = [n = 0]() mutable safe { return ++n; }; // expected-error {{no viable conversion}}
}

void shared_call_of_mutable(const function<int()>^ f) safe {
  (*f)(); // expected-error {{no matching function for call to object of type}}
}

void not_send() safe {
  send_function<void()> f = [r = std2::rc<int>(1)]() safe { }; // expected-error {{no viable conversion}}
}

void not_sync() safe {
  send_function<void() const> f = [c = std2::cell<int>(1)]() safe { }; // expected-error {{no viable conversion}}
}

void plain_to_thread() safe {
  function<void()> f = []() safe { };
  std2::thread t(rel f); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
}

void copies() safe {
  function<void()> f = []() safe { };
  function<void()> g = cpy f; // expected-error {{no matching constructor for initialization}}
}

void result_borrows() safe {
  function<const string^(const string^) const> f = // expected-error@std2/core.h:* {{whose result doesn't borrow}}
      [](const string^ s) safe -> const string^ { return s; };
}
