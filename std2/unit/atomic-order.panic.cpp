// The memory orders that std2::atomic and atomic_flag refuse: the ones that
// std::atomic leaves undefined for a load or a store, and a value that is no
// memory order. Every other order is accepted.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t load-release 2>&1 | FileCheck %s --check-prefix=LOAD
// RUN: not --crash %t load-acq-rel 2>&1 | FileCheck %s --check-prefix=LOAD
// RUN: not --crash %t test-release 2>&1 | FileCheck %s --check-prefix=LOAD
// RUN: not --crash %t store-consume 2>&1 | FileCheck %s --check-prefix=STORE
// RUN: not --crash %t store-acquire 2>&1 | FileCheck %s --check-prefix=STORE
// RUN: not --crash %t store-acq-rel 2>&1 | FileCheck %s --check-prefix=STORE
// RUN: not --crash %t clear-acquire 2>&1 | FileCheck %s --check-prefix=STORE
// RUN: not --crash %t load-cast 2>&1 | FileCheck %s --check-prefix=CAST
// RUN: not --crash %t store-cast 2>&1 | FileCheck %s --check-prefix=CAST
// RUN: not --crash %t add-cast 2>&1 | FileCheck %s --check-prefix=CAST
// RUN: not --crash %t exchange-cast 2>&1 | FileCheck %s --check-prefix=CAST
// RUN: not --crash %t compare-cast 2>&1 | FileCheck %s --check-prefix=CAST
// LOAD: a load can't have the memory order release or acq_rel
// STORE: a store can't have the memory order consume, acquire or acq_rel
// CAST: not a memory order

#feature on safety
#include <std2.h>

using order = std::memory_order;

void accepted() safe {
  std2::atomic<int> a(0);
  std2::atomic_flag f;
  for (order o : [order; 4]{order::relaxed, order::consume, order::acquire, order::seq_cst})
    if (a.load(o) != 0 || f.test(o)) std2::panic("load");
  for (order o : [order; 3]{order::relaxed, order::release, order::seq_cst}) {
    a.store(0, o);
    f.clear(o);
  }
  int n = 0;
  for (order o : [order; 6]{order::relaxed, order::consume, order::acquire, order::release,
                            order::acq_rel, order::seq_cst}) {
    a.fetch_add(1, o);
    ++n;
    int expected = n;
    if (!a.compare_exchange_strong(^expected, n, o)) std2::panic("compare_exchange");
    if (a.exchange(n, o) != n) std2::panic("exchange");
    f.test_and_set(o);
  }
}

int main() safe {
  accepted();
  std2::vector<std2::string_view> args = std2::args();
  if (args.size() < 2) return 0;
  std2::string_view mode = args[1];
  std2::atomic<int> a(1);
  std2::atomic_flag f;
  order bad = static_cast<order>(99);
  int one = 1;
  if (mode == "load-release") a.load(order::release);
  if (mode == "load-acq-rel") a.load(order::acq_rel);
  if (mode == "test-release") f.test(order::release);
  if (mode == "store-consume") a.store(1, order::consume);
  if (mode == "store-acquire") a.store(1, order::acquire);
  if (mode == "store-acq-rel") a.store(1, order::acq_rel);
  if (mode == "clear-acquire") f.clear(order::acquire);
  if (mode == "load-cast") a.load(bad);
  if (mode == "store-cast") a.store(1, bad);
  if (mode == "add-cast") a.fetch_add(1, bad);
  if (mode == "exchange-cast") a.exchange(1, bad);
  if (mode == "compare-cast") a.compare_exchange_weak(^one, 2, bad);
  return 0;
}
