// Differential fuzz driver: std2::priority_queue against
// std::priority_queue, with ints and with a reversed comparison, and
// std2::stack against a std::vector used as a stack.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 3000 | FileCheck %s
// CHECK: fuzz ok: 3000 inputs

#include "Inputs/fuzz.h"
#include "Inputs/std-side.h"
#include <cstring>
#include <functional>
#include <queue>
#include <string>
#include <vector>

#feature on safety
#include <std2.h>

static void heaps(FuzzInput& in) {
  std2::priority_queue<int> a{};
  std::priority_queue<int> b;
  auto greater = [](const int^ x, const int^ y) safe { return *y < *x; };
  std2::priority_queue<int, decltype(greater)> small_first(greater);
  std::priority_queue<int, std::vector<int>, std::greater<int>> small_model;
  while (!in.done()) {
    switch (mut in.byte() % 6) {
    case 0: case 1: case 2: {
      int x = mut in.value();
      mut a.push(x);
      fz::heap_push(mut b, x);
      mut small_first.push(x);
      fz::heap_push(mut small_model, x);
      break;
    }
    case 3: case 4: {
      auto got = mut a.pop();
      FUZZ_CHECK(got.is_some() == !b.empty());
      if (!b.empty()) {
        FUZZ_CHECK((rel got).or_panic() == b.top());
        fz::heap_pop(mut b);
      }
      auto low = mut small_first.pop();
      FUZZ_CHECK(low.is_some() == !small_model.empty());
      if (!small_model.empty()) {
        FUZZ_CHECK((rel low).or_panic() == small_model.top());
        fz::heap_pop(mut small_model);
      }
      break;
    }
    default: {
      if ((mut in.byte() & 15) == 0) {
        mut a.clear();
        while (!b.empty()) fz::heap_pop(mut b);
      }
      break;
    }
    }
    FUZZ_CHECK(a.size() == b.size());
    FUZZ_CHECK(a.empty() == b.empty());
    FUZZ_CHECK(small_first.size() == small_model.size());
    if (!b.empty()) FUZZ_CHECK(*a.top() == b.top());
    if (!small_model.empty()) FUZZ_CHECK(*small_first.top() == small_model.top());
  }
}

static std2::string text(unsigned n) {
  std2::string s{};
  for (unsigned i = 0; i <= n % 40; ++i) mut s.push(U'a' + (n + i) % 26);
  return rel s;
}

// A queue and a stack of strings: elements that own memory are moved
// around by the heap and dropped with the containers.
static void strings(FuzzInput& in) {
  std2::priority_queue<std2::string> heap{};
  std::priority_queue<std::string> heap_model;
  std2::stack<std2::string> stack{};
  std::vector<std::string> stack_model;
  while (!in.done()) {
    switch (mut in.byte() % 5) {
    case 0: case 1: {
      std2::string s = text(mut in.byte());
      std::string m(s.data(), s.size());
      fz::heap_push(mut heap_model, cpy m);
      fz::push_back(mut stack_model, cpy m);
      mut heap.push(cpy s);
      mut stack.push(rel s);
      break;
    }
    case 2: {
      auto got = mut heap.pop();
      FUZZ_CHECK(got.is_some() == !heap_model.empty());
      if (!heap_model.empty()) {
        std2::string s = (rel got).or_panic();
        FUZZ_CHECK(s.size() == heap_model.top().size());
        FUZZ_CHECK(std::memcmp(s.data(), heap_model.top().data(), s.size()) == 0);
        fz::heap_pop(mut heap_model);
      }
      break;
    }
    case 3: {
      auto got = mut stack.pop();
      FUZZ_CHECK(got.is_some() == !stack_model.empty());
      if (!stack_model.empty()) {
        std2::string s = (rel got).or_panic();
        FUZZ_CHECK(s.size() == stack_model.back().size());
        fz::pop_back(mut stack_model);
      }
      break;
    }
    default: {
      std2::stack<std2::string> copy = cpy stack;
      FUZZ_CHECK(copy.size() == stack.size());
      mut copy.pop();
      break;
    }
    }
    FUZZ_CHECK(heap.size() == heap_model.size());
    FUZZ_CHECK(stack.size() == stack_model.size());
    if (!stack_model.empty()) FUZZ_CHECK(stack.top().size() == stack_model.back().size());
  }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  if (mut in.byte() & 1)
    heaps(mut in);
  else
    strings(mut in);
  return 0;
}
