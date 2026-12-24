// The panics of nth_element, partial_sort, swap_ranges, random_engine,
// channel, semaphore and local_key.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -lpthread -lm -o %t
// RUN: %t
// RUN: not --crash %t nth 2>&1 | FileCheck %s --check-prefix=NTH
// RUN: not --crash %t partial 2>&1 | FileCheck %s --check-prefix=PARTIAL
// RUN: not --crash %t swap 2>&1 | FileCheck %s --check-prefix=SWAP
// RUN: not --crash %t integer 2>&1 | FileCheck %s --check-prefix=INTEGER
// RUN: not --crash %t real 2>&1 | FileCheck %s --check-prefix=REAL
// RUN: not --crash %t nan 2>&1 | FileCheck %s --check-prefix=REAL
// RUN: not --crash %t wide 2>&1 | FileCheck %s --check-prefix=REAL
// RUN: not --crash %t chance 2>&1 | FileCheck %s --check-prefix=CHANCE
// RUN: not --crash %t capacity 2>&1 | FileCheck %s --check-prefix=CAPACITY
// RUN: not --crash %t release 2>&1 | FileCheck %s --check-prefix=RELEASE
// RUN: not --crash %t making 2>&1 | FileCheck %s --check-prefix=MAKING
// RUN: not --crash %t destroyed 2>&1 | FileCheck %s --check-prefix=DESTROYED
// NTH: nth_element out of range
// PARTIAL: partial_sort of more elements than the slice has
// SWAP: swap_ranges of slices of different lengths
// INTEGER: uniform with high less than low
// REAL: uniform needs low less than high and a finite range
// CHANCE: chance with a probability not from 0 to 1
// CAPACITY: channel with a capacity of zero
// RELEASE: semaphore released past its largest count
// MAKING: local_key used by the function that makes its value
// DESTROYED: local_key used after its thread destroyed it

#include <limits>

#feature on safety
#include <std2.h>

using sv = std2::string_view;

int again() safe;
thread_local const std2::local_key<int> loop(again);
int again() safe { return loop.with([](const int^ x) safe { return *x; }); }

// Made first and so destroyed last: its destructor finds text destroyed.
struct last {
  std2::cell<bool> used;
  last() safe : used(false) { }
  ~last() safe;
};
thread_local const last at_end{};
thread_local const std2::local_key<std2::string> text([]() safe {
  return std2::string("a text that is too long to be stored in place, so on the heap");
});
last::~last() safe {
  if (used.get()) text.with([](const std2::string^ s) safe { std2::println(s->str()); });
}

int main() safe {
  std2::vector<sv> args = std2::args();
  if (args.size() < 2) return 0;
  sv mode = args[1];
  std2::vector<int> v{1, 2, 3};
  std2::vector<int> w{1, 2};
  std2::random_engine rng(1);
  const double largest = std::numeric_limits<double>::max();
  if (mode == "nth") std2::nth_element((mut v).slice(), 3);
  if (mode == "partial") std2::partial_sort((mut v).slice(), 4);
  if (mode == "swap") std2::swap_ranges((mut v).slice(), (mut w).slice());
  if (mode == "integer") mut rng.uniform(2, 1);
  if (mode == "real") mut rng.uniform(1.0, 1.0);
  if (mode == "nan") mut rng.uniform(0.0, std::numeric_limits<double>::quiet_NaN());
  if (mode == "wide") mut rng.uniform(-largest, largest);
  if (mode == "chance") mut rng.chance(1.5);
  if (mode == "capacity") std2::channel<int>(0);
  if (mode == "release") {
    std2::semaphore s(1);
    s.release(std::numeric_limits<std::size_t>::max());
  }
  if (mode == "making") again();
  if (mode == "destroyed")
    std2::thread([]() safe {
      unsafe { at_end.used.set(true); }
      text.with([](const std2::string^ s) safe { std2::println(s->str()); });
    }).join();
  return 0;
}
