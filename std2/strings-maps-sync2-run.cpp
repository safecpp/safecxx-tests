// More of std2: string replace, pop_back, to_upper / to_lower, lines, chars
// and find_first_of / find_last_of; map first, last, bounds and for_each;
// unordered reserve and set iteration; shared_mutex try_lock, atomic_flag,
// once_flag with call_once, and latch.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -lpthread -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t replace 2>&1 | FileCheck %s --check-prefix=REPLACE
// RUN: not --crash %t latch 2>&1 | FileCheck %s --check-prefix=LATCH

#feature on safety
#include <std2.h>

void show(std2::string_view label, std2::string_view s) safe {
  unsafe { printf("%.*s [%.*s]\n", (int)label.size(), label.data(), (int)s.size(), s.data()); }
}

long code(std2::optional<char32_t> c) safe {
  return match(c) -> long { .some(x) => (long)x; .none => -1; };
}

struct setup {
  std2::once_flag once;
  std2::atomic<int> runs;
  std2::latch ready;
  setup() safe : once(), runs(0), ready(3) { }
};

void bump(const std2::atomic<int>^ runs) safe { runs.fetch_add(1); }

void worker(std2::arc<setup> s) safe {
  const std2::atomic<int>^ runs = ^s->runs;
  std2::call_once(s->once, [runs]() safe { bump(runs); });
  s->ready.count_down();
}

int main(int argc, char** argv) safe {
  unsafe { char mode = argc > 1 ? argv[1][0] : ' '; }

  // strings
  std2::string s("hello world");
  mut s.replace(0, 5, "goodbye");
  show("replace", s);
  // CHECK: replace [goodbye world]
  mut s.replace(8, 100, "all");
  mut s.replace(0, 0, "> ");
  show("replace ends", s);
  // CHECK: replace ends [> goodbye all]
  std2::string accented("ab\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80");
  auto chars = accented.str().chars();
  unsafe { printf("chars"); }
  for (;;) {
    auto c = mut chars.next();
    if (c.is_none()) break;
    unsafe { printf(" %lx@%zu", code(rel c), chars.position()); }
  }
  unsafe { printf("\n"); }
  // CHECK: chars 61@1 62@2 e9@4 20ac@7 1f600@11
  long p1 = code(mut accented.pop_back());
  long p2 = code(mut accented.pop_back());
  long p3 = code(mut accented.pop_back());
  unsafe { printf("pop_back %lx %lx %lx %zu\n", p1, p2, p3, accented.size()); }
  // CHECK: pop_back 1f600 20ac e9 2
  mut accented.pop_back();
  mut accented.pop_back();
  unsafe { printf("pop_back empty %ld\n", code(mut accented.pop_back())); }
  // CHECK: pop_back empty -1
  std2::u16string wide(u"a\U0001f600");
  auto wchars = wide.str().chars();
  long w1 = code(mut wchars.next());
  long w2 = code(mut wchars.next());
  unsafe { printf("utf16 chars %lx %lx %ld\n", w1, w2, code(mut wchars.next())); }
  // CHECK: utf16 chars 61 1f600 -1

  std2::string mixed("Hello, W\xc3\xb6rld 42!");
  show("upper", mixed.to_upper());
  show("lower", mixed.to_lower());
  // CHECK: upper [HELLO, W{{..}}RLD 42!]
  // CHECK-NEXT: lower [hello, w{{..}}rld 42!]

  std2::string_view text = "one\ntwo\r\n\nlast";
  auto lines = text.lines();
  for (;;) {
    auto line = mut lines.next();
    if (line.is_none()) break;
    show("line", (rel line).or_panic());
  }
  // CHECK-NEXT: line [one]
  // CHECK-NEXT: line [two]
  // CHECK-NEXT: line []
  // CHECK-NEXT: line [last]
  auto ended = std2::string_view("a\n").lines();
  show("only", mut ended.next().or_panic());
  unsafe { printf("no last empty line %d\n", mut ended.next().is_none()); }
  // CHECK-NEXT: only [a]
  // CHECK-NEXT: no last empty line 1
  std2::string_view path = "dir/sub\\file.txt";
  unsafe { printf("find of %zu %zu %zu %d %zu\n", path.find_first_of("/\\"), path.find_first_of("/\\", 4), path.find_last_of("/\\"),
                  path.find_first_of("qz#") == std2::string_view::npos, s.find_last_of("abc")); }
  // CHECK: find of 3 7 7 1 10
  if (mode == 'r') {
    // REPLACE: string erase position is out of range
    mut s.replace(100, 1, "x");
  }

  // maps
  std2::flat_map<int, std2::string> m{};
  unsafe { printf("map empty %d %d\n", m.first().is_none(), m.last().is_none()); }
  // CHECK: map empty 1 1
  for (int k = 10; k <= 50; k += 10) mut m.insert(k, std2::to_string(k));
  int k25 = 25;
  int k30 = 30;
  int k99 = 99;
  unsafe { printf("map ends %d %d bounds %zu %zu %zu %zu %zu\n", m.first().or_panic()->key, m.last().or_panic()->key,
                  m.lower_bound(k25), m.upper_bound(k25), m.lower_bound(k30), m.upper_bound(k30), m.lower_bound(k99)); }
  // CHECK: map ends 10 50 bounds 2 2 2 3 5
  int total = 0;
  mut m.for_each([total = ^total](const int^ key, std2::string^ value) mutable safe {
    mut value.append("!");
    *total += *key;
  });
  int k10 = 10;
  show("for_each", *m.get(k10).or_panic());
  unsafe { printf("for_each total %d\n", total); }
  // CHECK: for_each [10!]
  // CHECK-NEXT: for_each total 150

  std2::unordered_map<int, int> h{};
  mut h.reserve(100);
  std::size_t buckets = h.bucket_count();
  for (int i = 0; i < 100; ++i) mut h.insert(i, i);
  unsafe { printf("reserve %d %d %zu\n", buckets >= 100, h.bucket_count() == buckets, h.size()); }
  // CHECK: reserve 1 1 100
  std2::unordered_set<int> hs{};
  mut hs.reserve(4);
  for (int i = 1; i <= 20; ++i) mut hs.insert(i);
  int sum = 0;
  int count = 0;
  auto keys = hs.iter();
  for (;;) {
    auto key = mut keys.next();
    if (key.is_none()) break;
    sum += *(rel key).or_panic();
    ++count;
  }
  unsafe { printf("set iter %d %d\n", count, sum); }
  // CHECK: set iter 20 210

  // locks and flags
  {
    std2::shared_mutex<int> sm(1);
    {
      auto reader = sm.lock_shared();
      // A thread holds one guard of a mutex at a time, so both fail here.
      unsafe { printf("try while shared %d %d\n", sm.try_lock().is_none(), sm.try_lock_shared().is_none()); }
      // CHECK: try while shared 1 1
    }
    {
      auto writer = sm.try_lock();
      unsafe { printf("try when free %d %d %d\n", writer.is_some(), sm.try_lock().is_none(), sm.try_lock_shared().is_none()); }
      // CHECK: try when free 1 1 1
    }
    unsafe { printf("released %d\n", sm.try_lock().is_some()); }
    // CHECK: released 1
  }
  std2::atomic_flag flag{};
  bool f1 = flag.test_and_set();
  bool f2 = flag.test_and_set();
  bool f3 = flag.test();
  flag.clear();
  unsafe { printf("flag %d %d %d %d\n", f1, f2, f3, flag.test()); }
  // CHECK: flag 0 1 1 0

  {
    std2::arc<setup> shared(setup{});
    unsafe { printf("latch before %d %d\n", shared->ready.try_wait(), shared->once.done()); }
    // CHECK: latch before 0 0
    std2::thread t1(worker, cpy shared);
    std2::thread t2(worker, cpy shared);
    std2::thread t3(worker, cpy shared);
    shared->ready.wait();
    unsafe { printf("once ran %d %d %d\n", shared->runs.load(), shared->once.done(), shared->ready.try_wait()); }
    // CHECK: once ran 1 1 1
    t1 rel.join();
    t2 rel.join();
    t3 rel.join();
    if (mode == 'l') {
      // LATCH: latch counted down below zero
      shared->ready.count_down();
    }
  }
  return 0;
}
