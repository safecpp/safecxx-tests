// Differential fuzz driver: the iterator adaptors of std2::views and the
// slice iterators against a std::vector<int> that each step changes the same
// way. A random chain of adaptors is stepped from either end, stopped at a
// random place and dropped there, over ints and over owned strings, so that a
// leak or a double drop is found too.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 3000 | FileCheck %s
// CHECK: fuzz ok: 3000 inputs

#include "Inputs/fuzz.h"
#include <algorithm>
#include <vector>

#feature on safety
#include <std2.h>

namespace views = std2::views;
using model = std::vector<int>;

// An item is an int, or a string that spells one and owns memory.
static int number(const int^ x) safe { return *x; }
static int number(const std2::string^ x) safe {
  return std2::parse<int>(x.str()).or_panic();
}
template<class T>
static T make(int n) safe {
  if constexpr (__is_same(T, int)) return n;
  else return std2::to_string(n);
}

template<class I>
concept from_back = requires { &I::next_back; };

template<class T>
static void check_item(std2::optional<T> x, bool some, int expected) {
  FUZZ_CHECK(x.is_some() == some);
  if (!some) return;
  T item = (rel x).or_panic();
  FUZZ_CHECK(number(^const item) == expected);
}

// Steps `it` from its ends, and sometimes stops before all is taken.
template<class T, class I>
static void walk(FuzzInput& in, I it, const model& m) {
  std::size_t lo = 0, hi = m.size();
  std::size_t steps = mut in.byte() % 4 == 0 ? mut in.below(hi + 1) : hi + 3;
  unsigned back = mut in.byte();
  for (std::size_t i = 0; i < steps; ++i) {
    if constexpr (from_back<I>) {
      if (back >> (i % 8) & 1) {
        check_item<T>(mut it.next_back(), lo < hi, lo < hi ? m[hi - 1] : 0);
        if (lo < hi) --hi;
        continue;
      }
    }
    check_item<T>(mut it.next(), lo < hi, lo < hi ? m[lo] : 0);
    if (lo < hi) ++lo;
  }
}

template<class T>
static std2::vector<T> filled(const model& m) {
  std2::vector<T> v{};
  for (int n : m) mut v.push_back(make<T>(n));
  return rel v;
}

static model numbers(FuzzInput& in, std::size_t most) {
  model m(mut in.below(most));
  for (int& n : m) n = mut in.value();
  return m;
}

template<class T, class I>
static void walk_all(I it, const model& m) {
  for (int n : m) check_item<T>(mut it.next(), true, n);
  check_item<T>(mut it.next(), false, 0);
}

// Uses up the items of `it` in one of the ways that end a chain.
template<class T, class I>
static void finish(FuzzInput& in, I it, const model& m) {
  switch (mut in.byte() % 10) {
  case 0: {
    std2::vector<T> all = std2::to<std2::vector<T>>(rel it);
    FUZZ_CHECK(all.size() == m.size());
    for (std::size_t i = 0; i < m.size(); ++i) FUZZ_CHECK(number(^const all[i]) == m[i]);
    break;
  }
  case 1:
    FUZZ_CHECK(std2::count(rel it) == m.size());
    break;
  case 2: {
    // What by_ref takes is gone from the source.
    std::size_t n = mut in.below(m.size() + 3);
    std::size_t taken = std::min(n, m.size());
    walk_all<T>(views::take(views::by_ref(^it), n), model(m.begin(), m.begin() + taken));
    walk<T>(mut in, rel it, model(m.begin() + taken, m.end()));
    break;
  }
  case 3: {
    auto peek = views::peekable(rel it);
    for (std::size_t i = 0; i < m.size() + 2;) {
      unsigned op = mut in.byte() % 3;
      bool some = i < m.size();
      if (op == 0) {
        std2::optional<const T^> x = mut peek.peek();
        FUZZ_CHECK(x.is_some() == some);
        if (some) FUZZ_CHECK(number((rel x).or_panic()) == m[i]);
        if (in.done()) ++i, check_item<T>(mut peek.next(), some, some ? m[i - 1] : 0);
      } else if (op == 1) {
        bool take = some && m[i] % 2 == 0;
        check_item<T>(mut peek.next_if([](const T^ x) safe -> bool { return number(x) % 2 == 0; }),
                      take, take ? m[i] : 0);
        if (take) ++i;
        else check_item<T>(mut peek.next(), some, some ? m[i] : 0), ++i;
      } else {
        check_item<T>(mut peek.next(), some, some ? m[i] : 0);
        ++i;
      }
    }
    break;
  }
  case 4: case 5: {
    bool slide = mut in.byte() % 2;
    std::size_t n = 1 + mut in.byte() % 5;
    auto check = [&](std2::optional<std2::vector<T>> x, std::size_t at, bool some) {
      FUZZ_CHECK(x.is_some() == some);
      if (!some) return;
      std2::vector<T> part = (rel x).or_panic();
      FUZZ_CHECK(part.size() == std::min(n, m.size() - at));
      for (std::size_t i = 0; i < part.size(); ++i) FUZZ_CHECK(number(^const part[i]) == m[at + i]);
    };
    if (slide) {
      auto runs = views::slide(rel it, n);
      std::size_t at = 0;
      for (; at + n <= m.size(); ++at) check(mut runs.next(), at, true);
      check(mut runs.next(), at, false);
      check(mut runs.next(), at, false);
    } else {
      auto parts = views::chunk(rel it, n);
      std::size_t at = 0;
      for (; at < m.size(); at += n) check(mut parts.next(), at, true);
      check(mut parts.next(), at, false);
      check(mut parts.next(), at, false);
    }
    break;
  }
  case 6: {
    // Running totals, until one is above a limit.
    int limit = mut in.value() * 2;
    model totals;
    int total = 0;
    for (int n : m) {
      if ((total += n) > limit) break;
      mut totals.push_back(total);
    }
    walk<T>(mut in, views::scan(rel it, 0, [limit](int^ sum, T x) safe -> std2::optional<T> {
      *sum += number(^const x);
      if (*sum > limit) return .none;
      return .some(make<T>(*sum));
    }), totals);
    break;
  }
  case 7: {
    // Pairs with another source, which may be the shorter one.
    model other = numbers(mut in, 20);
    auto pairs = views::zip(views::enumerate(rel it), filled<T>(other).into_iter());
    std::size_t n = std::min(m.size(), other.size());
    for (std::size_t i = 0; i < n; ++i) {
      auto p = (mut pairs.next()).or_panic();
      FUZZ_CHECK(p.first.first == i);
      FUZZ_CHECK(number(^const p.first.second) == m[i]);
      FUZZ_CHECK(number(^const p.second) == other[i]);
    }
    FUZZ_CHECK((mut pairs.next()).is_none());
    break;
  }
  default:
    walk<T>(mut in, rel it, m);
  }
}

// Adds up to Depth adaptors to `it`, whose items are those of m.
template<class T, int Depth, bool Short = true, class I>
static void chain(FuzzInput& in, I it, const model& m) {
  if constexpr (Depth == 0) {
    if constexpr (Short) finish<T>(mut in, rel it, m);
    else walk<T>(mut in, rel it, m);
  } else {
    std::size_t n = mut in.below(m.size() + 3);
    int k = mut in.value();
    auto below = [k](const T^ x) safe -> bool { return number(x) < k; };
    auto cut = std::find_if(m.begin(), m.end(), [k](int x) { return x >= k; });
    model r;
    switch (mut in.byte() % 9) {
    case 0:
      for (int x : m) mut r.push_back(x * 2 + k);
      chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::transform(rel it, [k](T x) safe -> T {
        return make<T>(number(^const x) * 2 + k);
      }), r);
      break;
    case 1:
      for (int x : m) if (x < k) mut r.push_back(x);
      chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::filter(rel it, below), r);
      break;
    case 2:
      mut r.assign(m.begin(), m.begin() + std::min(n, m.size()));
      chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::take(rel it, n), r);
      break;
    case 3:
      mut r.assign(m.begin() + std::min(n, m.size()), m.end());
      chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::drop(rel it, n), r);
      break;
    case 4:
      mut r.assign(m.begin(), cut);
      chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::take_while(rel it, below), r);
      break;
    case 5:
      mut r.assign(cut, m.end());
      chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::drop_while(rel it, below), r);
      break;
    case 6:
      for (std::size_t i = 0; i < m.size(); i += n + 1) mut r.push_back(m[i]);
      chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::stride(rel it, n + 1), r);
      break;
    case 7:
      if constexpr (from_back<I>) {
        mut r.assign(m.rbegin(), m.rend());
        chain<T, Depth - 1, Depth == 1 && Short>(mut in, views::reverse(rel it), r);
        break;
      }
      [[fallthrough]];
    default:
      chain<T, 0, Short>(mut in, rel it, m);
    }
  }
}

// How long the chains over T are. Compiling two over strings takes long.
#ifdef FUZZ_LIBFUZZER
template<class T> constexpr int depth = 2;
#else
template<class T> constexpr int depth = __is_same(T, int) ? 2 : 1;
#endif

template<class T>
static void start(FuzzInput& in) {
  model m = numbers(mut in, 60);
  switch (mut in.byte() % 5) {
  case 0: {
    std2::vector<T> v = filled<T>(m);
    chain<T, depth<T>, false>(mut in, views::transform(v.iter(), [](const T^ x) safe -> T { return cpy *x; }), m);
    break;
  }
  case 1: {
    model more = numbers(mut in, 30);
    auto both = views::concat(filled<T>(m).into_iter(), filled<T>(more).into_iter());
    mut m.insert(m.end(), more.begin(), more.end());
    chain<T, 1>(mut in, rel both, m);
    break;
  }
  case 2: {
    // Vectors in a vector, some of them empty, one after the other.
    std2::vector<std2::into_iterator<T>> parts{};
    mut m.clear();
    for (std::size_t i = mut in.byte() % 8; i; --i) {
      model part = numbers(mut in, 6);
      mut parts.push_back(filled<T>(part).into_iter());
      mut m.insert(m.end(), part.begin(), part.end());
    }
    chain<T, 1>(mut in, views::join((rel parts).into_iter()), m);
    break;
  }
  case 3:
    chain<T, 1>(mut in, filled<T>(m).into_iter(), m);
    break;
  default:
    chain<T, depth<T>, false>(mut in, filled<T>(m).into_iter(), m);
  }
}

// The pieces of a slice, in memory of exactly its size.
static void slices(FuzzInput& in) {
  model m = numbers(mut in, 40);
  std2::vector<int> v = filled<int>(m);
  mut v.shrink_to_fit();
  std::size_t n = 1 + mut in.byte() % 7;
  unsigned back = mut in.byte();
  auto same = [&](const [int; dyn]^ part, std::size_t from, std::size_t to) {
    FUZZ_CHECK((*part)~length == to - from);
    for (std::size_t i = from; i < to; ++i) FUZZ_CHECK((*part)[i - from] == m[i]);
  };
  // chunks: whole ones from the front, the short one last.
  {
    auto it = std2::chunks(v.slice(), n);
    std::size_t lo = 0, hi = (m.size() + n - 1) / n;
    for (std::size_t i = 0; lo < hi; ++i) {
      std::size_t at = back >> (i % 8) & 1 ? --hi : lo++;
      auto part = back >> (i % 8) & 1 ? mut it.next_back() : mut it.next();
      same((rel part).or_panic(), at * n, std::min(m.size(), at * n + n));
    }
    FUZZ_CHECK((mut it.next()).is_none() && (mut it.next_back()).is_none());
  }
  {
    auto it = std2::windows(v.slice(), n);
    std::size_t lo = 0, hi = m.size() < n ? 0 : m.size() - n + 1;
    for (std::size_t i = 0; lo < hi; ++i) {
      std::size_t at = back >> (i % 8) & 1 ? --hi : lo++;
      auto part = back >> (i % 8) & 1 ? mut it.next_back() : mut it.next();
      same((rel part).or_panic(), at, at + n);
    }
    FUZZ_CHECK((mut it.next()).is_none() && (mut it.next_back()).is_none());
  }
  {
    int k = mut in.value();
    auto it = std2::split(v.slice(), [k](const int^ x) safe -> bool { return *x == k; });
    std::size_t from = 0;
    while (true) {
      std::size_t to = std::find(m.begin() + from, m.end(), k) - m.begin();
      same((mut it.next()).or_panic(), from, to);
      if (to == m.size()) break;
      from = to + 1;
    }
    FUZZ_CHECK((mut it.next()).is_none());
  }
  // Every element is reached once through mutable pieces.
  for ([int; dyn]^ part : std2::chunks(mut v.slice(), n))
    for (int^ x : part) *x += 1;
  for (int^ x : views::reverse(mut v.iter())) *x *= 3;
  for (std::size_t i = 0; i < m.size(); ++i) FUZZ_CHECK(v[i] == (m[i] + 1) * 3);
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  switch (mut in.byte() % 3) {
  case 0: start<int>(mut in); break;
  case 1: start<std2::string>(mut in); break;
  default: slices(mut in);
  }
  return 0;
}
