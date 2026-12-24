// std2::function and std2::send_function: callables with and without state,
// called through a mutable and a shared borrow, arguments that own and that
// borrow, storing them in containers, dropping what they capture, and sending
// them to another thread.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;
using std2::function;
using std2::send_function;
using std2::string;
using std2::string_view;
using std2::vector;

int twice(int x) safe { return 2 * x; }

struct adder {
  int total;
  int operator()(self^, int x) safe { self->total += x; return self->total; }
};

struct alignas(64) aligned {
  char c;
  bool operator()(const self^) safe {
    return reinterpret_cast<std::uintptr_t>(addr *self) % 64 == 0;
  }
};

void calls() safe {
  function<int(int) const> plain = &twice;
  CHECK_EQ(plain(4), 8);
  function<int(int)> sum(adder{10});
  CHECK_EQ(mut sum(1), 11);
  CHECK_EQ(mut sum(2), 13);
  function<int()> count = [n = 0]() mutable safe { return ++n; };
  mut count();
  CHECK_EQ(mut count(), 2);
  function<bool() const> over(aligned{'x'});
  CHECK(over());
  // The result converts, and is dropped when R is void.
  function<long(int) const> wide = &twice;
  CHECK_EQ(wide(3), 6L);
  function<void(int) const> none = &twice;
  none(3);
}

void arguments() safe {
  function<string(string, string_view) const> append =
      [](string a, string_view b) safe { mut a += b; return rel a; };
  CHECK(append(string("a"), "b").str() == "ab");
  function<int(const string^) const> size =
      [](const string^ s) safe { return static_cast<int>(s->size()); };
  for (int i = 0; i < 2; ++i) {
    string s("four");
    CHECK_EQ(size(s), 4);
  }
  // Two borrows, unrelated to each other.
  function<void(vector<int>^, const int^) const> push =
      [](vector<int>^ v, const int^ x) safe { mut v->push_back(*x); };
  vector<int> v{};
  int seven = 7;
  push(^v, seven);
  CHECK_EQ(v[0], 7);
}

void ownership() safe {
  {
    function<int() const> f = [c = counted(5)]() safe { return c.value; };
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(f(), 5);
    function<int() const> g = rel f;
    CHECK_EQ(g(), 5);
    CHECK_EQ(unit::live(), 1);
    g = [c = counted(6)]() safe { return c.value; };
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(g(), 6);
    vector<function<int() const>> all{};
    mut all.push_back(rel g);
    for (int i = 0; i < 20; ++i)
      mut all.push_back([i, c = counted(i)]() safe { return i + c.value; });
    CHECK_EQ(unit::live(), 21);
    int sum = 0;
    for (const function<int() const>^ one : all) sum += (*one)();
    CHECK_EQ(sum, 386);
  }
  CHECK_EQ(unit::live(), 0);
  CHECK_EQ(unit::copies(), 0);
}

int apply(function<int(int) const> f, int x) safe { return f(x); }

void threads() safe {
  static_assert(send_function<void()>~is_send && send_function<void() const>~is_sync);
  static_assert(!function<void()>~is_send && !function<void()>~is_sync);
  CHECK_EQ(apply([](int x) safe { return x + 1; }, 1), 2);
  std2::arc<std2::mutex<int>> total(std2::mutex<int>(0));
  vector<send_function<void()>> jobs{};
  for (int i = 1; i <= 4; ++i)
    mut jobs.push_back([i, total = cpy total]() safe { auto guard = total->lock(); mut *guard += i; });
  vector<std2::thread> running{};
  while (!jobs.empty())
    mut running.push_back(std2::thread((mut jobs.pop_back()).or_panic()));
  for (std2::thread t : rel running) (rel t).join();
  CHECK_EQ(*total->lock(), 10);
}

// Captures may borrow what outlives the function.
auto steps_over/(a)(vector<int>^/a log, const int^/a by) safe -> vector<function<int(int)>/a> {
  vector<function<int(int)>/a> steps{};
  mut steps.push_back([log](int x) mutable safe { mut log->push_back(x); return x; });
  mut steps.push_back([by](int x) safe { return x + *by; });
  return rel steps;
}

struct button/(a) {
  function<void()>/a on_click;
};

void borrows() safe {
  int n = 3;
  function<int() const> f = [&n]() safe { return n; };
  CHECK_EQ(f(), 3);
  f = [p = ^const n]() safe { return *p + 1; };
  CHECK_EQ(f(), 4);
  vector<int> log{};
  {
    vector<function<int(int)>> steps = steps_over(^log, n);
    int x = 1;
    for (function<int(int)>^ step : ^steps) x = mut (*step)(x);
    CHECK_EQ(x, 4);
  }
  CHECK_EQ(log.size(), 1);
  int clicks = 0;
  {
    button b{[c = ^clicks]() mutable safe { ++*c; }};
    mut b.on_click();
    mut b.on_click();
  }
  CHECK_EQ(clicks, 2);
}

int main() {
  calls();
  arguments();
  ownership();
  threads();
  borrows();
}
