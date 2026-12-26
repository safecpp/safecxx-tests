// The examples of spec/std2-guide/function.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: function
void make_function() safe {
  int by = 3;
  vector<function<int(int) const>> steps;
  mut steps.push_back([by](int x) safe { return x + by; });
  mut steps.push_back([](int x) safe { return x * 2; });
  int n = 1;
  for (const function<int(int) const>^ step : steps)
    n = (*step)(n);
  assert(n == 8);
}

// example: function that borrows
void function_that_borrows() safe {
  int clicks = 0;
  {
    function<void()> on_click = [c = ^clicks]() mutable safe { *c += 1; };
    mut on_click();
    mut on_click();
  }  // the borrow of 'clicks' ends here
  assert(clicks == 2);
}

// example: operator()
void call_function() safe {
  function<int()> counter = [n = 0]() mutable safe { return ++n; };
  mut counter();
  assert(mut counter() == 2);

  function<int(int) const> twice = [](int x) safe { return 2 * x; };
  assert(twice(4) == 8);
}

// example: send_function
void make_send_function() safe {
  send_function<int(int) const> add_one = [](int x) safe { return x + 1; };
  assert(add_one(1) == 2);
}

// example: operator() of send_function
void call_send_function() safe {
  auto total = arc<atomic<int>>(atomic<int>(0));
  send_function<void()> job = [total = cpy total]() safe { total->fetch_add(5); };
  thread worker(rel job);  // the thread calls it
  (rel worker).join();
  assert(total->load() == 5);
}
// end

int main() {
  make_function(); function_that_borrows(); call_function();
  make_send_function(); call_send_function();
}
