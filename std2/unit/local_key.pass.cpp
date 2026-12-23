// std2::local_key: one value for each thread, made on first use and destroyed
// when the thread ends.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

static const std2::atomic<int> made(0);
static const std2::atomic<int> dropped(0);

struct tracked {
  std2::cell<int> value;
  tracked() safe : value(7) { ++made; }
  ~tracked() safe { ++dropped; }
};

thread_local const std2::local_key<tracked> key([]() safe { return tracked(); });
thread_local const std2::local_key<std2::ref_cell<std2::string>> name(
    []() safe { return std2::ref_cell<std2::string>(std2::string("start")); });

int add(int n) safe {
  return key.with([n](const tracked^ t) safe {
    t->value.set(t->value.get() + n);
    return t->value.get();
  });
}

int main() safe {
  // Nothing is made before the first use.
  CHECK_EQ(made.load(), 0);
  CHECK_EQ(add(1), 8);
  CHECK_EQ(add(1), 9);
  CHECK_EQ(made.load(), 1);

  auto h = std2::thread::spawn([]() safe {
    add(10);
    // One key's value can be used inside the use of another's, or of its own.
    return key.with([](const tracked^ t) safe {
      name.with([](const std2::ref_cell<std2::string>^ s) safe {
        auto g = s->borrow_mut();
        mut *g = std2::string("changed");
      });
      return t->value.get() + add(100);
    });
  });
  CHECK_EQ((rel h).join(), 17 + 117);
  CHECK_EQ(made.load(), 2);
  CHECK_EQ(dropped.load(), 1);

  // This thread's values are its own.
  CHECK_EQ(add(0), 9);
  CHECK(name.with([](const std2::ref_cell<std2::string>^ s) safe { return cpy *s->borrow(); }).str() == "start");

  // A thread that doesn't use the key makes nothing.
  std2::thread([]() safe { }).join();
  CHECK_EQ(made.load(), 2);
}
