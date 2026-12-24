// A thread_local variable is destroyed when its thread ends, while a borrow of
// it could have reached a thread that goes on. So a borrow of one ends by the
// time the function that makes it returns, as in Rust, and is never good for
// /static. What stays inside the function is accepted.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

// Constant-initialized with nothing to destroy, as naming one in safe code
// requires; see safe-context/static-variables.cpp for that rule.
struct Text {
  int length;
  int size(self const^) safe { return self->length; }
  std2::string_view str(self const^) safe { return "text"; }
};
struct S { static thread_local const Text member; };
thread_local const Text S::member{1};
thread_local const Text text{4};
thread_local constexpr int number = 3;
thread_local const [Text; 2] list{Text{1}, Text{2}};
thread_local const std2::cell<int> counter(0);
static const Text shared{1};

const Text^/static whole() safe { return ^const text; } // expected-error {{'text' is thread_local, so a borrow of it must end before the function returns}} \
  // expected-note {{the borrow could reach another thread and be used after this thread has ended and destroyed 'text'}}
const Text^/static of_member() safe { return ^const S::member; } // expected-error {{'member' is thread_local}}
const int^/static of_constexpr() safe { return ^const number; } // expected-error {{'number' is thread_local}}
const Text^/static element() safe { return ^const list[0]; } // expected-error {{'list' is thread_local}}
std2::string_view/static through_call() safe { return text.str(); } // expected-error {{'text' is thread_local}}
auto to_param/(a)(const int^/a) safe -> const Text^/a { return ^const text; } // expected-error {{'text' is thread_local}}

const Text^/static of_local() safe {
  thread_local const Text local{1};
  return ^const local; // expected-error {{'local' is thread_local}}
}

const Text^/static in_lambda() safe {
  auto l = []() safe -> const Text^/static { return ^const text; }; // expected-error {{'text' is thread_local}}
  return l();
}

void to_thread() safe {
  std2::thread t(+[](const Text^/static s) safe { std2::println(s->size()); }, ^const text); // expected-error {{'text' is thread_local}}
}

void branches(bool b) safe {
  const Text^/static s = ^const shared;
  if (b) s = ^const text; // expected-error {{'text' is thread_local}}
  std2::thread t(+[](const Text^/static s) safe { std2::println(s->size()); }, s);
}

// Kept by a variable that outlives the function.
void kept() safe {
  static const Text^/static const s = ^const text; // expected-error {{'text' is thread_local}}
}
void kept_by_thread_local() safe {
  thread_local const Text^/static const t = ^const text; // expected-error {{'text' is thread_local}}
}
static const Text^/static const at_namespace = ^const text; // expected-error {{'text' is thread_local, so a borrow of it must end before the initialization is complete}}
void default_argument(const Text^/static s = ^const text) safe; // expected-error {{'text' is thread_local, so a borrow of it must end before the initialization is complete}}
struct Holder/(a) { const Text^/a s = ^const text; }; // expected-error {{'text' is thread_local}}
Holder/static default_member() safe { return {}; }

// Accepted: the borrow ends inside the function, or is of something else.
int uses() safe {
  const Text^ s = ^const text;
  int n = s->size() + number;
  for (Text const^ e : list) n += e->size();
  counter.set(counter.get() + 1);
  return n + counter.get();
}
Text copies() safe { return cpy text; }
const Text^/static not_thread_local() safe { return ^const shared; }
void scoped() safe {
  const Text^ s = ^const text;
  std2::thread::scope([s]() safe { std2::println(s->size()); }, [s]() safe { std2::println(s->size()); });
}
