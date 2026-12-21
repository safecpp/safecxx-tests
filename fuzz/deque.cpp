// Differential fuzz driver: std2::deque and std2::queue against std::deque,
// with int elements and with string elements. The ring buffer's wrap-around
// and its growth while wrapped are where its unsafe code can go wrong.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 3000 | FileCheck %s
// CHECK: fuzz ok: 3000 inputs

#include "Inputs/fuzz.h"
#include "Inputs/std-side.h"
#include <cstring>
#include <deque>
#include <string>

#feature on safety
#include <std2.h>

static void same(const std2::deque<int>^ a, const std::deque<int>& b) {
  FUZZ_CHECK(a.size() == b.size());
  FUZZ_CHECK(a.empty() == b.empty());
  for (std::size_t i = 0; i < b.size(); ++i)
    FUZZ_CHECK(a[i] == b[i]);
  if (!b.empty()) {
    FUZZ_CHECK(*a.front() == b.front());
    FUZZ_CHECK(*a.back() == b.back());
  }
}

static void ints(FuzzInput& in) {
  std2::deque<int> a{};
  std::deque<int> b;
  while (!in.done()) {
    switch (mut in.byte() % 12) {
    case 0: case 1: case 2: {
      int x = mut in.value();
      mut a.push_back(x);
      fz::push_back(mut b, x);
      break;
    }
    case 3: case 4: {
      int x = mut in.value();
      mut a.push_front(x);
      fz::push_front(mut b, x);
      break;
    }
    case 5: case 6: {
      auto got = mut a.pop_front();
      FUZZ_CHECK(got.is_some() == !b.empty());
      if (!b.empty()) {
        FUZZ_CHECK((rel got).or_panic() == b.front());
        fz::pop_front(mut b);
      }
      break;
    }
    case 7: {
      auto got = mut a.pop_back();
      FUZZ_CHECK(got.is_some() == !b.empty());
      if (!b.empty()) {
        FUZZ_CHECK((rel got).or_panic() == b.back());
        fz::pop_back(mut b);
      }
      break;
    }
    case 8: {
      if (b.empty()) break;
      std::size_t i = mut in.below(b.size());
      int x = mut in.value();
      mut a[i] = x;
      fz::set_at(mut b, i, x);
      break;
    }
    case 9: {
      if ((mut in.byte() & 7) == 0) {
        mut a.clear();
        fz::clear(mut b);
      }
      break;
    }
    case 10: {
      std2::deque<int> c = cpy a;
      same(c, b);
      if (!b.empty()) {
        *mut c.front() = 99;
        FUZZ_CHECK(*a.front() == b.front());
      }
      break;
    }
    default: {
      // A burst, to grow the buffer while its contents wrap around.
      unsigned n = mut in.byte() % 40;
      for (unsigned i = 0; i < n; ++i) {
        mut a.push_back(static_cast<int>(i));
        fz::push_back(mut b, static_cast<int>(i));
      }
      break;
    }
    }
    same(a, b);
  }
}

static std2::string text(unsigned n) {
  std2::string s{};
  for (unsigned i = 0; i <= n % 40; ++i) mut s.push(U'a' + (n + i) % 26);
  return rel s;
}

static bool same_text(const std2::string^ a, const std::string& b) {
  return a.size() == b.size() && (b.empty() || std::memcmp(a.data(), b.data(), b.size()) == 0);
}

// A queue of strings, and the deque under it through its copy.
static void strings(FuzzInput& in) {
  std2::queue<std2::string> a{};
  std::deque<std::string> b;
  while (!in.done()) {
    switch (mut in.byte() % 6) {
    case 0: case 1: case 2: {
      std2::string s = text(mut in.byte());
      fz::push_back(mut b, std::string(s.data(), s.size()));
      mut a.push(rel s);
      break;
    }
    case 3: case 4: {
      auto got = mut a.pop();
      FUZZ_CHECK(got.is_some() == !b.empty());
      if (!b.empty()) {
        std2::string s = (rel got).or_panic();
        FUZZ_CHECK(same_text(s, b.front()));
        fz::pop_front(mut b);
      }
      break;
    }
    default: {
      std2::queue<std2::string> c = cpy a;
      FUZZ_CHECK(c.size() == a.size());
      mut c.pop();
      FUZZ_CHECK(a.size() == b.size());
      break;
    }
    }
    FUZZ_CHECK(a.size() == b.size());
    FUZZ_CHECK(a.empty() == b.empty());
    if (!b.empty()) {
      FUZZ_CHECK(same_text(a.front(), b.front()));
      FUZZ_CHECK(same_text(a.back(), b.back()));
    }
  }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  if (mut in.byte() & 1)
    ints(mut in);
  else
    strings(mut in);
  return 0;
}
