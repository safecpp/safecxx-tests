// Differential fuzz driver: std2::vector and the slice algorithms against
// std::vector and <algorithm>, with int elements and with string elements
// (which own memory, so relocation and drops are exercised).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 3000 | FileCheck %s
// CHECK: fuzz ok: 3000 inputs

#include "Inputs/fuzz.h"
#include "Inputs/std-side.h"
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#feature on safety
#include <std2.h>

static void same(const std2::vector<int>^ a, const std::vector<int>& b) {
  FUZZ_CHECK(a.size() == b.size());
  FUZZ_CHECK(a.empty() == b.empty());
  FUZZ_CHECK(a.capacity() >= a.size());
  for (std::size_t i = 0; i < b.size(); ++i)
    FUZZ_CHECK(a[i] == b[i]);
  if (!b.empty()) {
    FUZZ_CHECK(*a.front() == b.front());
    FUZZ_CHECK(*a.back() == b.back());
  }
}

static void ints(FuzzInput& in) {
  std2::vector<int> a{};
  std::vector<int> b;
  while (!in.done()) {
    switch (mut in.byte() % 30) {
    case 0: case 1: case 2: {
      int x = mut in.value();
      mut a.push_back(x);
      fz::push_back(mut b, x);
      break;
    }
    case 3: {
      auto got = mut a.pop_back();
      FUZZ_CHECK(got.is_some() == !b.empty());
      if (!b.empty()) {
        FUZZ_CHECK((rel got).or_panic() == b.back());
        fz::pop_back(mut b);
      }
      break;
    }
    case 4: {
      std::size_t i = mut in.below(b.size() + 1);
      int x = mut in.value();
      mut a.insert(i, x);
      fz::insert_at(mut b, i, x);
      break;
    }
    case 5: {
      if (b.empty()) break;
      std::size_t i = mut in.below(b.size());
      FUZZ_CHECK(mut a.remove(i) == b[i]);
      fz::erase_at(mut b, i);
      break;
    }
    case 6: {
      std::size_t n = mut in.below(b.size() + 3);
      mut a.truncate(n);
      fz::shrink_to(mut b, n);
      break;
    }
    case 7: {
      std::size_t n = mut in.below(64);
      int x = mut in.value();
      mut a.resize(n, x);
      fz::resize(mut b, n, x);
      break;
    }
    case 8: {
      std::size_t n = mut in.below(200);
      mut a.reserve(n);
      FUZZ_CHECK(a.capacity() >= n);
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
      int x = mut in.value();
      long want = fz::find_index(b, x);
      FUZZ_CHECK(a.contains(x) == (want >= 0));
      auto at = std2::find(a.slice(), x);
      FUZZ_CHECK(at.is_some() == (want >= 0));
      if (want >= 0)
        FUZZ_CHECK((rel at).or_panic() == static_cast<std::size_t>(want));
      break;
    }
    case 11: {
      std2::sort(mut a.slice());
      fz::sort(mut b);
      int x = mut in.value();
      FUZZ_CHECK(std2::lower_bound(a.slice(), x) == fz::lower_bound_index(b, x));
      FUZZ_CHECK(std2::binary_search(a.slice(), x) == fz::binary_search(b, x));
      break;
    }
    case 12: {
      std2::sort(mut a.slice(), [](const int^ p, const int^ q) safe { return *q < *p; });
      fz::sort_descending(mut b);
      break;
    }
    case 13: {
      std2::reverse(mut a.slice());
      fz::reverse(mut b);
      break;
    }
    case 14: {
      // A copy is equal, and appending it doubles the vector.
      std2::vector<int> c = cpy a;
      FUZZ_CHECK(c == a);
      FUZZ_CHECK(!(c < a) && !(a < c));
      if (b.size() < 2000) {
        mut a.append_range(c.slice());
        fz::append_self(mut b);
      }
      break;
    }
    case 15: {
      int x = mut in.value();
      std2::fill(mut a.slice(), x);
      fz::fill(mut b, x);
      break;
    }
    case 16: {
      // Copy the first half over the second half through two subslices
      // taken from separate vectors.
      std2::vector<int> c = cpy a;
      std::size_t h = b.size() / 2;
      std2::copy(std2::subslice(c.slice(), 0, h), std2::subslice(mut a.slice(), h, 2 * h));
      fz::copy_first_half(mut b, h);
      break;
    }
    case 17: {
      if (b.size() < 2) break;
      std::size_t i = mut in.below(b.size());
      std::size_t j = mut in.below(b.size());
      if (i == j) break;
      // Two elements of one vector can't both be borrowed mutably, so swap
      // through a local, as safe code has to.
      int t = a[i];
      mut a[i] = a[j];
      mut a[j] = t;
      fz::swap_at(mut b, i, j);
      break;
    }
    case 18: {
      std::size_t n = mut in.below(6);
      int v = mut in.value();
      std::vector<int> other(n, v);
      std2::vector<int> o{};
      mut o.resize(n, v);
      FUZZ_CHECK((a == o) == (b == other));
      FUZZ_CHECK((a < o) == (b < other));
      break;
    }
    case 19: {
      std::size_t first = mut in.below(b.size() + 1);
      std::size_t last = first + mut in.below(b.size() - first + 1);
      mut a.erase(first, last);
      fz::erase_span(mut b, first, last);
      break;
    }
    case 20: {
      if (b.size() > 2000) break;
      std::size_t i = mut in.below(b.size() + 1);
      std::size_t n = mut in.below(5);
      int x = mut in.value();
      std::vector<int> other(n, x);
      std2::vector<int> o = std2::vector<int>::with_capacity(n);
      mut o.resize(n, x);
      if (mut in.byte() & 1) {
        mut a.insert_range(i, o.slice());
        fz::insert_span(mut b, i, other);
      } else {
        mut a.append(rel o);
        fz::insert_span(mut b, b.size(), other);
      }
      break;
    }
    case 21: {
      mut a.shrink_to_fit();
      FUZZ_CHECK(a.capacity() == a.size());
      break;
    }
    case 22: {
      int x = mut in.value();
      mut a.retain([x](const int^ e) safe { return *e != x; });
      fz::erase_value(mut b, x);
      break;
    }
    case 23: {
      mut a.dedup();
      fz::unique(mut b);
      break;
    }
    case 24: {
      std::size_t mid = mut in.below(b.size() + 1);
      std2::rotate(mut a.slice(), mid);
      fz::rotate(mut b, mid);
      break;
    }
    case 25: {
      auto lo = std2::min_element(a.slice());
      auto hi = std2::max_element(a.slice());
      FUZZ_CHECK(lo.is_some() == !b.empty());
      if (!b.empty()) {
        FUZZ_CHECK(static_cast<long>((rel lo).or_panic()) == fz::min_index(b));
        FUZZ_CHECK(static_cast<long>((rel hi).or_panic()) == fz::max_index(b));
      }
      break;
    }
    case 26: {
      std2::stable_sort(mut a.slice());
      fz::sort(mut b);
      int x = mut in.value();
      FUZZ_CHECK(std2::upper_bound(a.slice(), x) == fz::upper_bound_index(b, x));
      break;
    }
    case 27: {
      // After a partition the matching elements come first, and the vector
      // holds the same elements as before.
      int x = mut in.value();
      std::size_t n = std2::partition(mut a.slice(), [x](const int^ e) safe { return *e < x; });
      FUZZ_CHECK(n == fz::count_less(b, x));
      for (std::size_t i = 0; i < a.size(); ++i)
        FUZZ_CHECK((a[i] < x) == (i < n));
      std2::sort(mut a.slice());
      fz::sort(mut b);
      break;
    }
    case 28: {
      int x = mut in.value();
      int lo = mut in.value();
      int hi = lo + static_cast<int>(mut in.byte() % 8);
      FUZZ_CHECK(std2::clamp(x, lo, hi) == (x < lo ? lo : hi < x ? hi : x));
      int old = std2::exchange(^x, lo);
      FUZZ_CHECK(x == lo);
      std2::optional<int> some = .some(old);
      std2::optional<int> other = .some(lo);
      FUZZ_CHECK((some == other) == (old == lo));
      break;
    }
    default: {
      int x = mut in.value();
      int y = mut in.value();
      FUZZ_CHECK(std2::min(x, y) == (y < x ? y : x));
      FUZZ_CHECK(std2::max(x, y) == (x < y ? y : x));
      int x0 = x;
      int y0 = y;
      std2::swap(^x, ^y);
      FUZZ_CHECK(x == y0 && y == x0);
      break;
    }
    }
    same(a, b);
  }
}

static std2::string text(unsigned n) {
  // Long enough, sometimes, not to be a small string in std::string.
  std2::string s{};
  for (unsigned i = 0; i <= n % 40; ++i) mut s.push(U'a' + (n + i) % 26);
  return rel s;
}

static bool same_text(const std2::string^ a, const std::string& b) {
  return a.size() == b.size() && (b.empty() || std::memcmp(a.data(), b.data(), b.size()) == 0);
}

static void strings(FuzzInput& in) {
  std2::vector<std2::string> a{};
  std::vector<std::string> b;
  while (!in.done()) {
    switch (mut in.byte() % 14) {
    case 10: {
      std::size_t first = mut in.below(b.size() + 1);
      std::size_t last = first + mut in.below(b.size() - first + 1);
      mut a.erase(first, last);
      fz::erase_span(mut b, first, last);
      break;
    }
    case 11: {
      mut a.dedup();
      fz::unique(mut b);
      mut a.shrink_to_fit();
      break;
    }
    case 12: {
      // Drop the strings of one length, then put copies of the rest in the
      // middle.
      std::size_t len = 1 + mut in.byte() % 40;
      mut a.retain([len](const std2::string^ e) safe { return e.size() != len; });
      for (std::size_t i = b.size(); i > 0; --i)
        if (b[i - 1].size() == len) fz::erase_at(mut b, i - 1);
      if (b.size() < 200) {
        std2::vector<std2::string> c = cpy a;
        std::size_t at = mut in.below(b.size() + 1);
        mut a.insert_range(at, c.slice());
        std::vector<std::string> d = cpy b;
        fz::insert_span(mut b, at, d);
      }
      break;
    }
    case 13: {
      std2::stable_sort(mut a.slice());
      fz::sort(mut b);
      std::size_t mid = mut in.below(b.size() + 1);
      std2::rotate(mut a.slice(), mid);
      fz::rotate(mut b, mid);
      break;
    }
    case 0: case 1: case 2: {
      std2::string s = text(mut in.byte());
      fz::push_back(mut b, std::string(s.data(), s.size()));
      mut a.push_back(rel s);
      break;
    }
    case 3: {
      auto got = mut a.pop_back();
      FUZZ_CHECK(got.is_some() == !b.empty());
      if (!b.empty()) fz::pop_back(mut b);
      break;
    }
    case 4: {
      std::size_t i = mut in.below(b.size() + 1);
      std2::string s = text(mut in.byte());
      fz::insert_at(mut b, i, std::string(s.data(), s.size()));
      mut a.insert(i, rel s);
      break;
    }
    case 5: {
      if (b.empty()) break;
      std::size_t i = mut in.below(b.size());
      std2::string s = mut a.remove(i);
      FUZZ_CHECK(same_text(s, b[i]));
      fz::erase_at(mut b, i);
      break;
    }
    case 6: {
      std::size_t n = mut in.below(b.size() + 2);
      mut a.truncate(n);
      fz::shrink_to(mut b, n);
      break;
    }
    case 7: {
      std::size_t n = mut in.below(24);
      std2::string s = text(mut in.byte());
      fz::resize(mut b, n, std::string(s.data(), s.size()));
      mut a.resize(n, rel s);
      break;
    }
    case 8: {
      std2::sort(mut a.slice());
      fz::sort(mut b);
      break;
    }
    default: {
      std2::vector<std2::string> c = cpy a;
      std2::reverse(mut c.slice());
      std2::reverse(mut c.slice());
      FUZZ_CHECK(c == a);
      break;
    }
    }
    FUZZ_CHECK(a.size() == b.size());
    for (std::size_t i = 0; i < b.size(); ++i)
      FUZZ_CHECK(same_text(a[i], b[i]));
  }
}

// A stable sort keeps elements with equal keys in their original order:
// pairs are ordered by their first member only, and the second members
// show whether the order was kept.
static void stable(FuzzInput& in) {
  std2::vector<std2::pair<int, int>> a{};
  std::vector<std::pair<int, int>> b;
  int tag = 0;
  while (!in.done()) {
    int key = mut in.value();
    mut a.push_back(std2::make_pair(key, tag));
    fz::push_back(mut b, std::make_pair(key, tag));
    ++tag;
  }
  std2::stable_sort(mut a.slice(), [](const std2::pair<int, int>^ x, const std2::pair<int, int>^ y) safe {
    return x->first < y->first;
  });
  fz::stable_sort_by_first(mut b);
  FUZZ_CHECK(a.size() == b.size());
  for (std::size_t i = 0; i < b.size(); ++i) {
    FUZZ_CHECK(a[i].first == b[i].first);
    FUZZ_CHECK(a[i].second == b[i].second);
  }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  switch (mut in.byte() % 3) {
  case 0: ints(mut in); break;
  case 1: strings(mut in); break;
  default: stable(mut in); break;
  }
  return 0;
}
