// std2::pair (members, copies, comparisons, make_pair) and std2::chrono
// (durations, clocks, time points) with this_thread::sleep_for.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t overflow 2>&1 | FileCheck %s --check-prefix=OVERFLOW

#feature on safety
#include <std2.h>

int main(int argc, char** argv) safe {
  std2::pair<int, std2::string> p(1, std2::string("one"));
  std2::pair<int, std2::string> q = cpy p;
  mut q.second += "!";
  mut q.first = 2;
  unsafe { printf("pair %d %.*s %d %.*s\n", p.first, (int)p.second.size(), p.second.data(), q.first, (int)q.second.size(), q.second.data()); }
  // CHECK: pair 1 one 2 one!
  auto r = std2::make_pair(1, 2);
  auto s = std2::make_pair(1, 3);
  auto t = std2::make_pair(1, 2);
  unsafe { printf("pair cmp %d %d %d %d %d\n", r == t, r != s, r < s, s < r, r < t); }
  // CHECK: pair cmp 1 1 1 0 0

  namespace chrono = std2::chrono;
  chrono::duration d = chrono::seconds(2) + chrono::milliseconds(500);
  unsafe { printf("duration %ld %ld %ld %ld %.1f\n", (long)d.count(), (long)d.to_microseconds(), (long)d.to_milliseconds(), (long)d.to_seconds(), d.to_seconds_double()); }
  // CHECK: duration 2500000000 2500000 2500 2 2.5
  chrono::duration e = (chrono::minutes(1) - chrono::seconds(30)) * 4 / 3;
  unsafe { printf("arith %ld %ld\n", (long)e.to_seconds(), (long)chrono::hours(1).to_seconds()); }
  // CHECK: arith 40 3600
  unsafe { printf("cmp %d %d %d %d\n", d < e, d == d, chrono::nanoseconds(-5) < chrono::duration(), d >= e); }
  // CHECK: cmp 1 1 1 0

  // The steady clock never goes backwards, and a sleep lasts at least as
  // long as asked.
  auto start = chrono::steady_clock::now();
  std2::this_thread::sleep_for(chrono::milliseconds(20));
  std2::this_thread::sleep_for(chrono::milliseconds(-20));
  std2::this_thread::yield();
  auto stop = chrono::steady_clock::now();
  chrono::duration elapsed = stop - start;
  unsafe { printf("steady %d %d %d\n", stop >= start, elapsed >= chrono::milliseconds(20), (start + elapsed) == stop); }
  // CHECK: steady 1 1 1

  // The wall clock is past 2020-01-01.
  auto now = chrono::system_clock::now();
  unsafe { printf("system %d\n", now.time_since_epoch() > chrono::seconds(1577836800)); }
  // CHECK: system 1

  if (argc > 1) {
    // OVERFLOW: chrono duration arithmetic overflowed
    chrono::duration big = chrono::hours(1000000) * 1000000;
    unsafe { printf("%ld\n", (long)big.count()); }
  }
  return 0;
}
