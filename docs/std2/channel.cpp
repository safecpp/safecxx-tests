// The examples of spec/std2-guide/channel.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: channel
void channel_construct() safe {
  auto ch = channel<int>();
  sender<int> tx = rel ch.0;
  receiver<int> rx = rel ch.1;
  thread t([tx = rel tx]() safe {
    for (int i : views::iota(1, 4))
      tx.send(i).or_panic();
  });
  int sum = 0;
  for (int x : rel rx)  // ends when the thread has dropped 'tx'
    sum += x;
  (rel t).join();
  assert(sum == 6);
}

// example: channel with a capacity
void channel_with_capacity() safe {
  auto ch = channel<int>(2);
  ch.0.send(1).or_panic();
  ch.0.send(2).or_panic();
  assert(ch.0.try_send(3).is_err());  // full: 'send' would wait
}

// example: try_send_error
void read_try_send_error() safe {
  auto ch = channel<int>(1);
  ch.0.send(1).or_panic();
  int refused = match (ch.0.try_send(2).err_or_panic()) -> int {
    .full(value) => value;
    .closed(value) => -1;
  };
  assert(refused == 2);
}

// example: sender
void sender_copy() safe {
  auto ch = channel<int>();
  sender<int> tx = rel ch.0;
  receiver<int> rx = rel ch.1;
  thread a([tx = cpy tx]() safe { tx.send(1).or_panic(); });
  thread b([tx = cpy tx]() safe { tx.send(2).or_panic(); });
  drp tx;  // otherwise the loop below would wait for it
  int sum = 0;
  for (int x : rel rx)
    sum += x;
  assert(sum == 3);
  (rel a).join();
  (rel b).join();
}

// example: sender::send
void sender_send() safe {
  auto ch = channel<string>();
  sender<string> tx = rel ch.0;
  receiver<string> rx = rel ch.1;
  tx.send(string("first")).or_panic();
  assert(rx.recv().or_panic() == "first");
  drp rx;
  string back = tx.send(string("second")).err_or_panic();
  assert(back == "second");
}

// example: sender::try_send
void sender_try_send() safe {
  auto ch = channel<int>(1);
  sender<int> tx = rel ch.0;
  receiver<int> rx = rel ch.1;
  assert(tx.try_send(1).is_ok());
  assert(tx.try_send(2).is_err());  // no room
  assert(rx.recv().or_panic() == 1);
  assert(tx.try_send(3).is_ok());
}

// example: receiver::recv
void receiver_recv() safe {
  auto ch = channel<int>();
  sender<int> tx = rel ch.0;
  receiver<int> rx = rel ch.1;
  thread t([tx = rel tx]() safe { tx.send(5).or_panic(); });
  assert(rx.recv().or_panic() == 5);  // waits for the value
  assert(rx.recv().is_none());        // no sender is left
  (rel t).join();
}

// example: receiver::try_recv
void receiver_try_recv() safe {
  auto ch = channel<int>();
  assert(ch.1.try_recv().is_none());
  ch.0.send(1).or_panic();
  assert(ch.1.try_recv().or_panic() == 1);
}

// example: receiver::recv_for
void receiver_recv_for() safe {
  auto ch = channel<int>();
  assert(ch.1.recv_for(chrono::milliseconds(1)).is_none());
  ch.0.send(1).or_panic();
  assert(ch.1.recv_for(chrono::milliseconds(1)).or_panic() == 1);
}

// example: receiver::next
void receiver_next() safe {
  auto ch = channel<int>();
  sender<int> tx = rel ch.0;
  receiver<int> rx = rel ch.1;
  for (int i : views::iota(0, 5))
    tx.send(i).or_panic();
  // By borrow, so that 'rx' can still be used afterwards.
  assert(sum(views::take(views::by_ref(^rx), 3)) == 3);
  assert((mut rx.next()).or_panic() == 3);
}
// end

// example: try_channel
void try_channel_example() safe {
  assert(try_channel<int>(0).is_none());
  auto [tx, rx] = try_channel<int>(2).or_panic();
  assert(tx.try_send(1).is_ok());
  assert(rx.try_recv().or_panic() == 1);
}
// end

int main() {
  try_channel_example();
  channel_construct(); channel_with_capacity(); read_try_send_error();
  sender_copy(); sender_send(); sender_try_send(); receiver_recv();
  receiver_try_recv(); receiver_recv_for(); receiver_next();
}
