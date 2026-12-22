// std2::channel: values arrive in order from each sender; recv waits, and
// ends once every sender is gone; try_recv and recv_for don't wait (long);
// send fails, giving the value back, once the receiver is gone; values not
// received are dropped once; the receiver iterates.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;
namespace views = std2::views;

// Counts its drops in a shared counter.
struct tracked {
  std2::arc<std2::atomic<int>> drops;
  int value;

  tracked(std2::arc<std2::atomic<int>> d, int v) safe : drops(rel d), value(v) { }
  ~tracked() safe { ++*drops; }
};

void one_thread() safe {
  auto ch = std2::channel<int>();
  std2::sender<int> tx = rel ch.0;
  std2::receiver<int> rx = rel ch.1;
  CHECK(rx.try_recv().is_none());
  tx.send(1).or_panic();
  tx.send(2).or_panic();
  CHECK_EQ(rx.recv().or_panic(), 1);
  CHECK_EQ(rx.try_recv().or_panic(), 2);
  CHECK(rx.try_recv().is_none());
  // Nothing comes: recv_for gives up.
  auto start = chrono::steady_clock::now();
  CHECK(rx.recv_for(chrono::milliseconds(20)).is_none());
  CHECK((chrono::steady_clock::now() - start) >= chrono::milliseconds(20));
  CHECK(rx.recv_for(chrono::milliseconds(-5)).is_none());
  // Once every sender is gone, recv gives none at once.
  tx.send(3).or_panic();
  drp tx;
  CHECK_EQ(rx.recv().or_panic(), 3);
  CHECK(rx.recv().is_none());
  CHECK(rx.recv().is_none());
}

// Several producers, each on its own thread with its own copy of the
// sender; each one's values arrive in the order it sent them.
void producers() safe {
  auto ch = std2::channel<std2::pair<int, int>>();
  std2::sender<std2::pair<int, int>> tx = rel ch.0;
  std2::receiver<std2::pair<int, int>> rx = rel ch.1;
  std2::vector<std2::thread> threads{};
  for (int id = 0; id < 4; ++id) {
    mut threads.push_back(std2::thread([t = cpy tx, id]() safe {
      for (int i = 0; i < 500; ++i) t.send(std2::pair<int, int>(id, i)).or_panic();
    }));
  }
  drp tx;
  int next[4] = {0, 0, 0, 0};
  int received = 0;
  // The loop ends when the four threads have dropped their senders.
  for (std2::pair<int, int> p : rel rx) {
    CHECK_EQ(p.second, next[p.first]);
    ++next[p.first];
    ++received;
  }
  CHECK_EQ(received, 2000);
  for (std2::thread t : (rel threads).into_iter()) t rel.join();
}

// recv waits for a value from another thread.
void waiting() safe {
  auto ch = std2::channel<std2::string>();
  std2::receiver<std2::string> rx = rel ch.1;
  std2::thread t([s = rel ch.0]() safe {
    std2::this_thread::sleep_for(chrono::milliseconds(10));
    s.send(std2::string("late")).or_panic();
  });
  CHECK(rx.recv().or_panic() == std2::string_view("late"));
  CHECK(rx.recv().is_none());
  t rel.join();
}

// The receiver is gone: send gives the value back, untouched.
void receiver_gone() safe {
  auto ch = std2::channel<std2::string>();
  std2::sender<std2::string> tx = rel ch.0;
  drp ch.1;
  std2::expected<(), std2::string> r = tx.send(std2::string("back"));
  CHECK(r.is_err());
  CHECK((rel r).err_or_panic() == std2::string_view("back"));
}

// Values not received are dropped exactly once, when the receiver goes;
// values still in flight when the last sender goes are received.
void drops() safe {
  std2::arc<std2::atomic<int>> dropped(std2::atomic<int>(0));
  {
    auto ch = std2::channel<tracked>();
    std2::sender<tracked> tx = rel ch.0;
    std2::receiver<tracked> rx = rel ch.1;
    tx.send(tracked(cpy dropped, 1)).or_panic();
    tx.send(tracked(cpy dropped, 2)).or_panic();
    tx.send(tracked(cpy dropped, 3)).or_panic();
    {
      tracked first = rx.recv().or_panic();
      CHECK_EQ(first.value, 1);
    }
    CHECK_EQ(dropped->load(), 1);
    drp rx;
    CHECK_EQ(dropped->load(), 3);
    // A value sent after the receiver is gone comes back and is dropped by
    // the caller.
    CHECK(tx.send(tracked(cpy dropped, 4)).is_err());
    CHECK_EQ(dropped->load(), 4);
  }
  CHECK_EQ(dropped->load(), 4);
  {
    auto ch = std2::channel<tracked>();
    std2::sender<tracked> tx = rel ch.0;
    std2::receiver<tracked> rx = rel ch.1;
    tx.send(tracked(cpy dropped, 5)).or_panic();
    drp tx;
    CHECK_EQ(rx.recv().or_panic().value, 5);
  }
  CHECK_EQ(dropped->load(), 5);
}

// views::by_ref iterates the receiver and keeps it.
void by_ref() safe {
  auto ch = std2::channel<int>();
  std2::sender<int> tx = rel ch.0;
  std2::receiver<int> rx = rel ch.1;
  for (int i = 0; i < 5; ++i) tx.send(i).or_panic();
  CHECK_EQ(std2::sum(views::take(views::by_ref(^rx), 3)), 3);
  CHECK_EQ(rx.recv().or_panic(), 3);
}

int main() safe {
  one_thread();
  producers();
  waiting();
  receiver_gone();
  drops();
  by_ref();
  return 0;
}
