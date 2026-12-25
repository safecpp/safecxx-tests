// What local_key::with lends ends with the call: it can't be returned, kept in
// a variable outside or given to a thread. A key can't be shared by threads,
// copied, or made from a function with captures.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using text = const std2::string^;
thread_local const std2::local_key<std2::string> key([]() safe { return std2::string("a"); });

const std2::string^/static returned() safe {
  return key.with([](const std2::string^ s) safe -> const std2::string^ { return s; }); // expected-error {{'key' is thread_local, so a borrow of it must end before the function returns}}
}

void kept() safe {
  std2::string start("start");
  text out = ^const start;
  key.with([o = ^out](const std2::string^ s) mutable safe { *o = s; }); // expected-error {{lifetime may not live long enough: the lifetime of 's' must outlive the lifetime of 'o'}}
  std2::println(out->str());
}

void to_thread() safe {
  key.with([](const std2::string^ s) safe {
    std2::thread t([s]() safe { std2::println(s->str()); }); // expected-error {{lifetime may not live long enough: the lifetime of 's' must outlive /static}}
  });
}

// Not sync, so two threads can't be given a borrow of one.
void shared() safe {
  const std2::local_key<int> a([]() safe { return 1; });
  std2::thread::scope([k = ^const a]() safe { k->with([](const int^ x) safe { return *x; }); }); // expected-error {{no matching function for call to 'scope'}}
}

void copied() safe {
  const std2::local_key<int> a([]() safe { return 1; });
  auto b = cpy a; // expected-error {{call to deleted constructor of 'std2::local_key<int>'}}
}

void captures(int n) safe {
  const std2::local_key<int> a([n]() safe { return n; }); // expected-error {{no matching constructor for initialization of 'const std2::local_key<int>'}}
}
