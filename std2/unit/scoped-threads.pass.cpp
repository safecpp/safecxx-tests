// std2::thread::scope and scope_each: threads that borrow locals, shared
// and mutably, are all joined before the call returns, so the borrows are
// usable again after it; values moved into a function are dropped once.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace views = std2::views;

std2::vector<int> numbers(int n) safe {
  std2::vector<int> v{};
  for (int i = 1; i <= n; ++i) mut v.push_back(i);
  return rel v;
}

// Three threads read one vector and each writes its own result.
void shared_and_mutable_borrows() safe {
  std2::vector<int> v = numbers(100);
  long sum = 0;
  long squares = 0;
  int largest = 0;
  std2::thread::scope(
    [r = ^mut sum, s = v.slice()]() mutable safe { for (const int^ x : s) *r += *x; },
    [r = ^mut squares, s = v.slice()]() mutable safe { for (const int^ x : s) *r += *x * *x; },
    [r = ^mut largest, s = v.slice()]() mutable safe {
      for (const int^ x : s) if (*x > *r) *r = *x;
    });
  CHECK_EQ(sum, 5050L);
  CHECK_EQ(squares, 338350L);
  CHECK_EQ(largest, 100);
  // The borrows have ended: v can change again.
  mut v.push_back(101);
  CHECK_EQ(v.size(), 101u);
}

// Threads that share a mutex through a shared borrow.
void shared_mutex_borrow() safe {
  std2::mutex<int> m(0);
  auto add = [r = ^const m]() safe {
    for (int i = 0; i < 1000; ++i) {
      auto guard = r.lock();
      *mut guard += 1;
    }
  };
  std2::thread::scope(cpy add, cpy add, cpy add, cpy add);
  CHECK_EQ(*mut m.lock(), 4000);
}

// A value moved into a function is the thread's, and is dropped there.
void owned_captures() safe {
  std2::arc<std2::atomic<int>> runs(std2::atomic<int>(0));
  std2::string text("owned");
  std2::thread::scope(
    [t = rel text, r = cpy runs]() safe { if (t == std2::string_view("owned")) ++*r; },
    [r = cpy runs]() safe { ++*r; });
  CHECK_EQ(runs->load(), 2);
}

// No functions: nothing runs, and the call returns.
void none() safe {
  std2::thread::scope();
}

// scope_each: a thread per item, each given its item.
void each_item() safe {
  std2::vector<int> v = numbers(8);
  std2::thread::scope_each(mut v.iter(), [](int^ x) safe { *x *= 10; });
  CHECK_EQ(v[0], 10);
  CHECK_EQ(v[7], 80);

  // Items that pair a part of the input with the place for its result.
  std2::vector<int> input = numbers(4);
  std2::vector<int> out{};
  mut out.resize(4, 0);
  std2::thread::scope_each(views::zip(input.iter(), mut out.iter()),
      [](std2::pair<const int^, int^> p) safe { *p.second = *p.first * *p.first; });
  CHECK_EQ(out[0], 1);
  CHECK_EQ(out[3], 16);

  // A shared function that borrows: an atomic all the threads add to.
  std2::atomic<int> total(0);
  std2::thread::scope_each(input.iter(), [t = ^const total](const int^ x) safe { t->fetch_add(*x); });
  CHECK_EQ(total.load(), 10);

  // Owned items, moved to their threads.
  std2::vector<std2::string> words{};
  mut words.push_back(std2::string("a"));
  mut words.push_back(std2::string("bb"));
  mut words.push_back(std2::string("ccc"));
  std2::atomic<std::size_t> length(0);
  std2::thread::scope_each((rel words).into_iter(),
      [l = ^const length](std2::string w) safe { l->fetch_add(w.size()); });
  CHECK_EQ(length.load(), 6u);

  // No items.
  std2::vector<int> empty{};
  std2::thread::scope_each(empty.iter(), [](const int^) safe { });
}

// A scope inside a thread of a scope.
void nested() safe {
  int a = 0;
  int b = 0;
  std2::thread::scope(
    [ra = ^mut a, rb = ^mut b]() mutable safe {
      std2::thread::scope([r = ^mut *ra]() mutable safe { *r = 1; }, [r = ^mut *rb]() mutable safe { *r = 2; });
    });
  CHECK_EQ(a, 1);
  CHECK_EQ(b, 2);
}

int main() safe {
  shared_and_mutable_borrows();
  shared_mutex_borrow();
  owned_captures();
  none();
  each_item();
  nested();
  return 0;
}
