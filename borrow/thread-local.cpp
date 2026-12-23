// A thread_local variable is destroyed when its thread ends, while a borrow of
// it could have reached a thread that goes on. So a borrow of one ends by the
// time the function that makes it returns, as in Rust, and is never good for
// /static. What stays inside the function is accepted.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

struct S { static thread_local const std2::string member; };
thread_local const std2::string S::member("m");
thread_local const std2::string text("t");
thread_local constexpr int number = 3;
thread_local const std2::vector<std2::string> list{};
thread_local const std2::cell<int> counter(0);
static const std2::string shared("s");

const std2::string^/static whole() safe { return ^const text; } // expected-error {{'text' is thread_local, so a borrow of it must end before the function returns}} \
  // expected-note {{the borrow could reach another thread and be used after this thread has ended and destroyed 'text'}}
const std2::string^/static of_member() safe { return ^const S::member; } // expected-error {{'member' is thread_local}}
const int^/static of_constexpr() safe { return ^const number; } // expected-error {{'number' is thread_local}}
const std2::string^/static element() safe { return list[0]; } // expected-error {{'list' is thread_local}}
std2::string_view/static through_call() safe { return text.str(); } // expected-error {{'text' is thread_local}}
auto to_param/(a)(const int^/a) safe -> const std2::string^/a { return ^const text; } // expected-error {{'text' is thread_local}}

const std2::string^/static of_local() safe {
  thread_local const std2::string local("l");
  return ^const local; // expected-error {{'local' is thread_local}}
}

const std2::string^/static in_lambda() safe {
  auto l = []() safe -> const std2::string^/static { return ^const text; }; // expected-error {{'text' is thread_local}}
  return l();
}

void to_thread() safe {
  std2::thread t(+[](const std2::string^/static s) safe { std2::println(*s); }, ^const text); // expected-error {{'text' is thread_local}}
}

void branches(bool b) safe {
  const std2::string^/static s = ^const shared;
  if (b) s = ^const text; // expected-error {{'text' is thread_local}}
  std2::thread t(+[](const std2::string^/static s) safe { std2::println(*s); }, s);
}

// Kept by a variable that outlives the function.
void kept() safe {
  static const std2::string^/static const s = ^const text; // expected-error {{'text' is thread_local}}
}
void kept_by_thread_local() safe {
  thread_local const std2::string^/static const t = ^const text; // expected-error {{'text' is thread_local}}
}
static const std2::string^/static const at_namespace = ^const text; // expected-error {{'text' is thread_local, so a borrow of it must end before the initialization is complete}}
void default_argument(const std2::string^/static s = ^const text) safe; // expected-error {{'text' is thread_local, so a borrow of it must end before the initialization is complete}}
struct Holder/(a) { const std2::string^/a s = ^const text; }; // expected-error {{'text' is thread_local}}
Holder/static default_member() safe { return {}; }

// Accepted: the borrow ends inside the function, or is of something else.
int uses() safe {
  const std2::string^ s = ^const text;
  int n = (int)s->size() + number;
  for (std2::string const^ e : list) n += (int)e->size();
  counter.set(counter.get() + 1);
  return n + counter.get();
}
std2::string copies() safe { return cpy text; }
const std2::string^/static not_thread_local() safe { return ^const shared; }
void scoped() safe {
  const std2::string^ s = ^const text;
  std2::thread::scope([s]() safe { std2::println(*s); }, [s]() safe { std2::println(*s); });
}
