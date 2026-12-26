// Differential fuzz driver: std2::deque and std2::queue against std::deque,
// with int elements and with string elements, at both ends and in the
// middle. The ring buffer's wrap-around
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
    switch (mut in.byte() % 24) {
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
    case 11: {
      std::size_t i = mut in.below(b.size() + 1);
      int x = mut in.value();
      mut a.insert(i, x);
      fz::insert_at(mut b, i, x);
      break;
    }
    case 12: case 13: {
      if (b.empty()) break;
      std::size_t i = mut in.below(b.size());
      FUZZ_CHECK(mut a.remove(i) == b[i]);
      fz::erase_at(mut b, i);
      break;
    }
    case 14: {
      std::size_t n = mut in.below(b.size() + 4);
      mut a.truncate(n);
      fz::shrink_to(mut b, n);
      break;
    }
    case 15: {
      std::size_t n = mut in.byte() % 50;
      int x = mut in.value();
      mut a.resize(n, x);
      fz::resize(mut b, n, x);
      break;
    }
    case 16: {
      int x = mut in.value();
      mut a.retain([x](const int^ e) safe { return *e != x; });
      fz::erase_value(mut b, x);
      break;
    }
    case 17: {
      mut a.shrink_to_fit();
      FUZZ_CHECK(a.capacity() >= a.size());
      break;
    }
    case 18: {
      std::size_t n = mut in.byte();
      mut a.reserve(n);
      FUZZ_CHECK(a.capacity() >= n);
      break;
    }
    case 19: {
      if (b.empty()) break;
      std::size_t i = mut in.below(b.size());
      std::size_t j = mut in.below(b.size());
      mut a.swap(i, j);
      fz::swap_at(mut b, i, j);
      break;
    }
    case 20: {
      std::size_t i = 0;
      for (int^ x : mut a.iter()) {
        *x += 1;
        fz::set_at(mut b, i, *x);
        ++i;
      }
      FUZZ_CHECK(i == b.size());
      break;
    }
    case 21: {
      // By value: the elements not taken are dropped with the iterator.
      std2::deque<int> c = cpy a;
      std::size_t n = mut in.below(b.size() + 1);
      auto it = (rel c).into_iter();
      for (std::size_t i = 0; i < n; ++i)
        FUZZ_CHECK((mut it.next()).or_panic() == b[i]);
      break;
    }
    case 22: {
      // Equal whatever the position of the elements in the buffer.
      std2::deque<int> c{};
      for (const int^ x : a.iter()) mut c.push_back(*x);
      FUZZ_CHECK(a == c);
      mut c.push_front(0);
      FUZZ_CHECK(a != c);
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

// A deque of strings, changed in the middle as well: each string is dropped
// or given back exactly once.
static void middle(FuzzInput& in) {
  std2::deque<std2::string> a{};
  std::deque<std::string> b;
  while (!in.done()) {
    std::size_t i = mut in.below(b.size() + 1);
    switch (mut in.byte() % 9) {
    case 0: case 1: case 2: {
      std2::string s = text(mut in.byte());
      fz::insert_at(mut b, i, std::string(s.data(), s.size()));
      mut a.insert(i, rel s);
      break;
    }
    case 3: {
      std2::string s = text(mut in.byte());
      fz::push_front(mut b, std::string(s.data(), s.size()));
      mut a.push_front(rel s);
      break;
    }
    case 4: case 5: {
      if (i >= b.size()) break;
      std2::string s = mut a.remove(i);
      FUZZ_CHECK(same_text(s, b[i]));
      fz::erase_at(mut b, i);
      break;
    }
    case 6: {
      mut a.truncate(i);
      fz::shrink_to(mut b, i);
      break;
    }
    case 7: {
      std2::string s = text(mut in.byte());
      std::size_t n = i + mut in.byte() % 5;
      fz::resize(mut b, n, std::string(s.data(), s.size()));
      mut a.resize(n, rel s);
      break;
    }
    default: {
      std2::deque<std2::string> c = cpy a;
      FUZZ_CHECK(a == c);
      auto it = (rel c).into_iter();
      for (std::size_t k = 0; k < i; ++k)
        FUZZ_CHECK(same_text((mut it.next()).or_panic(), b[k]));
      mut a.shrink_to_fit();
      break;
    }
    }
    FUZZ_CHECK(a.size() == b.size());
    for (std::size_t k = 0; k < b.size(); ++k) FUZZ_CHECK(same_text(a[k], b[k]));
  }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  switch (mut in.byte() % 4) {
  case 0: strings(mut in); break;
  case 1: middle(mut in); break;
  default: ints(mut in); break;
  }
  return 0;
}
