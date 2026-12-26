// std2 additions: string_view split, trim, single-character find and
// checked construction; mutex try_lock and condition_variable; set; deque
// and queue.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -lpthread -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t sep 2>&1 | FileCheck %s --check-prefix=SEP
// RUN: not --crash %t two 2>&1 | FileCheck %s --check-prefix=TWO

#feature on safety
#include <std2.h>

struct Noisy {
  int id;
  explicit Noisy(int i) safe : id(i) { }
  Noisy(Noisy const^ rhs) safe : id(rhs->id + 100) { }
  ~Noisy() safe { unsafe { printf("drop %d\n", id); } }
};

void show(std2::string_view label, std2::string_view s) safe {
  unsafe { printf("%.*s [%.*s]\n", (int)label.size(), label.data(), (int)s.size(), s.data()); }
}

struct shared {
  std2::mutex<int> value;
  std2::condition_variable changed;
  shared() safe : value(0), changed() { }
};

void producer(std2::arc<shared> s) safe {
  std2::this_thread::sleep_for(std2::chrono::milliseconds(20));
  {
    auto guard = s->value.lock();
    *mut guard = 42;
  }
  s->changed.notify_all();
}

int main(int argc, char** argv) safe {
  unsafe { char mode = argc > 1 ? argv[1][0] : ' '; }

  // strings
  std2::string_view csv = "a,,bc,";
  auto pieces = csv.split(",");
  for (;;) {
    auto piece = mut pieces.next();
    if (piece.is_none()) break;
    show("piece", (rel piece).or_panic());
  }
  // CHECK: piece [a]
  // CHECK-NEXT: piece []
  // CHECK-NEXT: piece [bc]
  // CHECK-NEXT: piece []
  auto words = std2::string_view("one => two").split(" => ");
  show("first", mut words.next().or_panic());
  show("second", mut words.next().or_panic());
  unsafe { printf("third %d\n", mut words.next().is_none()); }
  // CHECK: first [one]
  // CHECK-NEXT: second [two]
  // CHECK-NEXT: third 1
  std2::string_view padded = " \t text here\r\n";
  show("trim", padded.trim());
  show("trim_start", padded.trim_start().substr(0, 4));
  show("trim_end", padded.trim_end().substr(2));
  show("trim all", std2::string_view(" \n ").trim());
  // CHECK: trim [text here]
  // CHECK-NEXT: trim_start [text]
  // CHECK-NEXT: trim_end [ text here]
  // CHECK-NEXT: trim all []
  unsafe { printf("find char %zu %zu %d\n", csv.find(','), csv.find(',', 2), csv.find('x') == std2::string_view::npos); }
  // CHECK: find char 1 2 1
  std2::string owned("  key = value  ");
  show("string trim", owned.trim());
  unsafe { printf("string find char %zu\n", owned.find('=')); }
  // CHECK: string trim [key = value]
  // CHECK-NEXT: string find char 6
  std2::vector<char> bytes{};
  mut bytes.push_back('o');
  mut bytes.push_back('k');
  unsafe { printf("checked good %d\n", std2::checked_string_view(bytes.slice()).is_some()); }
  mut bytes.push_back((char)0x80);
  unsafe { printf("checked bad %d\n", std2::checked_string_view(bytes.slice()).is_none()); }
  // CHECK: checked good 1
  // CHECK-NEXT: checked bad 1
  if (mode == 's') {
    // SEP: split with an empty separator
    auto bad = csv.split("");
  }

  // try_lock
  {
    std2::mutex<int> m(1);
    {
      auto held = m.lock();
      unsafe { printf("try while held %d\n", m.try_lock().is_none()); }
      // CHECK: try while held 1
    }
    auto again = m.try_lock();
    unsafe { printf("try when free %d\n", again.is_some()); }
    // CHECK: try when free 1
  }

  // condition_variable
  {
    std2::arc<shared> s(shared{});
    std2::thread t(producer, cpy s);
    {
      auto guard = s->value.lock();
      while (*guard == 0) mut guard.wait(s->changed);
      unsafe { printf("waited %d\n", *guard); }
      // CHECK: waited 42
      bool notified = mut guard.wait_for(s->changed, std2::chrono::milliseconds(10));
      unsafe { printf("timed out %d\n", !notified); }
      // CHECK: timed out 1
    }
    t rel.join();
    if (mode == 't') {
      // TWO: condition_variable used with two mutexes
      std2::mutex<int> other(0);
      auto guard = other.lock();
      mut guard.wait_for(s->changed, std2::chrono::milliseconds(1));
    }
  }

  // set
  {
    std2::set<int> s{};
    bool a = mut s.insert(3);
    bool b = mut s.insert(1);
    bool c = mut s.insert(3);
    mut s.insert(2);
    int one = 1;
    int nine = 9;
    unsafe { printf("set %d %d %d %zu %d %d\n", a, b, c, s.size(), s.contains(one), s.contains(nine)); }
    // CHECK: set 1 1 0 3 1 0
    for (const int^ k : s.iter()) unsafe { printf(" %d", *k); }
    unsafe { printf("\n"); }
    // CHECK-NEXT: 1 2 3
    std2::set<int> copy = cpy s;
    bool removed = mut s.remove(one);
    bool missing = mut s.remove(nine);
    unsafe { printf("set remove %d %d %zu %d %d\n", removed, missing, s.size(), *s.first().or_panic(), s == copy); }
    // CHECK: set remove 1 0 2 2 0
  }

  // deque
  {
    std2::deque<int> d{};
    for (int i = 0; i < 6; ++i) mut d.push_back(i);
    for (int i = 0; i < 4; ++i) mut d.pop_front();
    // The ring wraps around here, and then grows while wrapped.
    for (int i = 6; i < 20; ++i) mut d.push_back(i);
    mut d.push_front(-1);
    bool ordered = d[0] == -1;
    for (std::size_t i = 1; i < d.size(); ++i)
      if (d[i] != (int)i + 3) ordered = false;
    unsafe { printf("deque %zu %d %d %d\n", d.size(), ordered, *d.front(), *d.back()); }
    // CHECK: deque 17 1 -1 19
    *mut d.back() = 99;
    mut d[1] = 44;
    int last = mut d.pop_back().or_panic();
    int first = mut d.pop_front().or_panic();
    int second = mut d.pop_front().or_panic();
    unsafe { printf("deque ends %d %d %d %zu\n", last, first, second, d.size()); }
    // CHECK: deque ends 99 -1 44 14
    std2::deque<int> copy = cpy d;
    mut d.clear();
    unsafe { printf("deque clear %zu %d %zu %d\n", d.size(), mut d.pop_front().is_none(), copy.size(), *copy.front()); }
    // CHECK: deque clear 0 1 14 5
  }
  {
    std2::deque<Noisy> d{};
    mut d.push_back(Noisy(2));
    mut d.push_front(Noisy(1));
    mut d.push_back(Noisy(3));
    unsafe { printf("popping\n"); }
    {
      Noisy n = mut d.pop_front().or_panic();
      unsafe { printf("popped %d\n", n.id); }
    }
    // CHECK: popping
    // CHECK-NEXT: popped 1
    // CHECK-NEXT: drop 1
    unsafe { printf("leaving\n"); }
    // CHECK-NEXT: leaving
    // CHECK-NEXT: drop 2
    // CHECK-NEXT: drop 3
  }

  // queue
  {
    std2::queue<std2::string> q{};
    mut q.push(std2::string("first"));
    mut q.push(std2::string("second"));
    unsafe { printf("queue %zu %.*s %.*s\n", q.size(), (int)q.front().size(), q.front().data(), (int)q.back().size(), q.back().data()); }
    // CHECK: queue 2 first second
    std2::string out = mut q.pop().or_panic();
    mut q.pop();
    unsafe { printf("queue pop %.*s %d %d\n", (int)out.size(), out.data(), q.empty(), mut q.pop().is_none()); }
    // CHECK: queue pop first 1 1
  }
  unsafe { printf("end\n"); }
  // CHECK: end
  // CHECK-NOT: drop
  return 0;
}
