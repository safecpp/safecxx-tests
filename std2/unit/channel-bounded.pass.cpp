// A channel with a capacity: a sender waits while the queue is full, try_send
// gives the value back, and a waiting sender goes on when the receiver takes a
// value or is dropped.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;

int rejected(std2::expected<(), std2::try_send_error<std2::string>> r, std2::string_view text) safe {
  return match((rel r).err_or_panic()) -> int {
    .full(s) => s.str() == text ? 1 : 0;
    .closed(s) => s.str() == text ? 2 : 0;
  };
}

void one_thread() safe {
  auto ch = std2::channel<std2::string>(2);
  auto tx = rel ch.0;
  auto rx = rel ch.1;
  tx.send(std2::string("a")).or_panic();
  tx.try_send(std2::string("b")).or_panic();
  CHECK_EQ(rejected(tx.try_send(std2::string("c")), "c"), 1);
  CHECK(rx.recv().or_panic().str() == "a");
  tx.try_send(std2::string("d")).or_panic();
  CHECK(rx.try_recv().or_panic().str() == "b");
  CHECK(rx.recv_for(chrono::milliseconds(1)).or_panic().str() == "d");
  CHECK(rx.recv_for(chrono::milliseconds(1)).is_none());
  drp rx;
  CHECK_EQ(rejected(tx.try_send(std2::string("e")), "e"), 2);
  CHECK(tx.send(std2::string("f")).err_or_panic().str() == "f");

  // Without a capacity, try_send never finds the queue full.
  auto open = std2::channel<int>();
  for (int i : std2::views::iota(0, 1000)) open.0.try_send(i).or_panic();
}

// Fast senders and a slow receiver: at most capacity values are ever queued,
// and all arrive, each sender's in order.
void producers() safe {
  auto ch = std2::channel<std2::pair<int, int>>(3);
  auto tx = rel ch.0;
  auto rx = rel ch.1;
  std2::arc<std2::atomic<int>> queued(std2::atomic<int>(0));
  std2::vector<std2::thread> threads{};
  for (int id : std2::views::iota(0, 4))
    mut threads.push_back(std2::thread([t = cpy tx, q = cpy queued, id]() safe {
      for (int i = 0; i < 500; ++i) {
        t.send(std2::pair<int, int>(id, i)).or_panic();
        ++*q;
      }
    }));
  drp tx;
  int next[4] = {0, 0, 0, 0};
  int received = 0;
  for (std2::pair<int, int> p : rel rx) {
    CHECK_EQ(p.second, next[p.first]);
    ++next[p.first];
    ++received;
    // Counted as sent, and not yet received: what is in the queue, plus the
    // values that the loop has taken since the count.
    CHECK(queued->load() <= received + 3);
  }
  CHECK_EQ(received, 2000);
  for (std2::thread t : (rel threads).into_iter()) (rel t).join();
}

// Senders that wait for room get their values back when the receiver goes.
void receiver_dropped() safe {
  auto ch = std2::channel<int>(1);
  auto tx = rel ch.0;
  auto rx = rel ch.1;
  tx.send(0).or_panic();
  std2::vector<std2::join_handle<int>> waiting{};
  for (int i : std2::views::iota(1, 4))
    mut waiting.push_back(std2::thread::spawn([t = cpy tx, i]() safe {
      return t.send(i).err_or_panic();
    }));
  std2::this_thread::sleep_for(chrono::milliseconds(20));
  drp rx;
  int sum = 0;
  for (std2::join_handle<int> h : (rel waiting).into_iter()) sum += (rel h).join();
  CHECK_EQ(sum, 6);
}

int main() safe {
  one_thread();
  producers();
  receiver_dropped();
}
