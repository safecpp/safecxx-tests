// std2::views reverse, take_while, drop_while, stride, join, flat_map,
// peekable and scan, and the consuming functions find_if, position, min,
// max, sum, product and to<C>, over shared borrows, mutable borrows and
// values.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;
using std2::ordering;
namespace views = std2::views;

std2::vector<int> numbers(int n) safe {
  std2::vector<int> v{};
  for (int i = 1; i <= n; ++i) mut v.push_back(i);
  return rel v;
}

using ints = std2::vector<int>;

bool less_than_3(const int^ const^ x) safe { return **x < 3; }
bool is_even(const int^ const^ x) safe { return **x % 2 == 0; }

void reverse() safe {
  std2::vector<int> v = numbers(5);
  std2::vector<int> seen{};
  for (const int^ x : views::reverse(v.iter())) mut seen.push_back(*x);
  CHECK(seen == ints{5, 4, 3, 2, 1});

  // Reversed twice is forwards.
  CHECK(std2::to<std2::vector<int>>(views::transform(views::reverse(views::reverse(v.iter())),
      [](const int^ x) safe -> int { return *x; })) == ints{1, 2, 3, 4, 5});

  // Through transform and filter, which step their source from the back.
  CHECK(std2::to<std2::vector<int>>(views::reverse(views::transform(v.iter(),
      [](const int^ x) safe -> int { return *x * 10; }))) == ints{50, 40, 30, 20, 10});
  CHECK(std2::to<std2::vector<int>>(views::transform(views::reverse(views::filter(v.iter(), is_even)),
      [](const int^ x) safe -> int { return *x; })) == ints{4, 2});

  // Mutable borrows, from the back.
  int k = 0;
  for (int^ x : views::reverse(mut v.iter())) *x += 10 * ++k;
  CHECK(v == ints{51, 42, 33, 24, 15});

  // Values: the elements are moved out from the back, and the ones not
  // taken are dropped with the iterator.
  std2::vector<std2::string> words{};
  mut words.push_back(std2::string("one"));
  mut words.push_back(std2::string("two"));
  mut words.push_back(std2::string("three"));
  auto back = views::reverse((rel words).into_iter());
  CHECK(mut back.next().or_panic() == sv("three"));
  CHECK(mut back.next().or_panic() == sv("two"));

  // Taking from both ends meets in the middle.
  std2::vector<int> w = numbers(3);
  auto both = views::reverse(w.iter());
  CHECK_EQ(*mut both.next().or_panic(), 3);
  CHECK_EQ(*mut both.next_back().or_panic(), 1);
  CHECK_EQ(*mut both.next().or_panic(), 2);
  CHECK(mut both.next().is_none());
  CHECK(mut both.next_back().is_none());

  std2::vector<int> empty{};
  CHECK_EQ(std2::count(views::reverse(empty.iter())), 0u);
}

void take_and_drop_while() safe {
  std2::vector<int> v = ints{1, 2, 5, 1, 2};
  // Stops at the first item that fails, even though later ones would pass.
  CHECK(std2::to<std2::vector<int>>(views::transform(views::take_while(v.iter(), less_than_3),
      [](const int^ x) safe -> int { return *x; })) == ints{1, 2});
  CHECK(std2::to<std2::vector<int>>(views::transform(views::drop_while(v.iter(), less_than_3),
      [](const int^ x) safe -> int { return *x; })) == ints{5, 1, 2});

  // take_while stays done after the failing item.
  auto t = views::take_while(v.iter(), less_than_3);
  CHECK_EQ(std2::count(views::by_ref(^t)), 2u);
  CHECK(mut t.next().is_none());

  // All pass, none pass, and empty.
  CHECK_EQ(std2::count(views::take_while(v.iter(), [](const int^ const^) safe -> bool { return true; })), 5u);
  CHECK_EQ(std2::count(views::take_while(v.iter(), [](const int^ const^) safe -> bool { return false; })), 0u);
  CHECK_EQ(std2::count(views::drop_while(v.iter(), [](const int^ const^) safe -> bool { return true; })), 0u);
  CHECK_EQ(std2::count(views::drop_while(v.iter(), [](const int^ const^) safe -> bool { return false; })), 5u);

  // A predicate that counts its calls: drop_while stops asking once an
  // item fails.
  int calls = 0;
  CHECK_EQ(std2::count(views::drop_while(v.iter(), [c = ^mut calls](const int^ const^ x) mutable safe -> bool {
    ++*c;
    return **x < 3;
  })), 3u);
  CHECK_EQ(calls, 3);

  // A predicate that borrows a local: the items borrow only the source, so
  // they outlive the view and the local.
  std2::optional<const int^> first{};
  {
    int limit = 4;
    auto big = views::drop_while(v.iter(), [l = ^const limit](const int^ const^ x) safe -> bool { return **x < *l; });
    first = mut big.next();
  }
  CHECK_EQ(*(rel first).or_panic(), 5);
}

void stride() safe {
  std2::vector<int> v = numbers(6);
  CHECK(std2::to<std2::vector<int>>(views::transform(views::stride(v.iter(), 2),
      [](const int^ x) safe -> int { return *x; })) == ints{1, 3, 5});
  CHECK(std2::to<std2::vector<int>>(views::transform(views::stride(v.iter(), 4),
      [](const int^ x) safe -> int { return *x; })) == ints{1, 5});
  CHECK_EQ(std2::count(views::stride(v.iter(), 1)), 6u);
  CHECK_EQ(std2::count(views::stride(v.iter(), 100)), 1u);
  std2::vector<int> empty{};
  CHECK_EQ(std2::count(views::stride(empty.iter(), 3)), 0u);
}

void join_and_flat_map() safe {
  std2::vector<std2::vector<int>> vv{};
  mut vv.push_back(ints{1, 2});
  mut vv.push_back(std2::vector<int>{});
  mut vv.push_back(ints{3});
  mut vv.push_back(std2::vector<int>{});

  auto inner = [](const std2::vector<int>^ w) safe { return w.iter(); };
  CHECK(std2::to<std2::vector<int>>(views::transform(views::join(views::transform(vv.iter(), inner)),
      [](const int^ x) safe -> int { return *x; })) == ints{1, 2, 3});
  CHECK_EQ(std2::sum(views::flat_map(vv.iter(), inner)), 6);

  // Mutable borrows of the inner elements.
  for (int^ x : views::flat_map(mut vv.iter(), [](std2::vector<int>^ w) safe { return mut w.iter(); }))
    *x *= 10;
  CHECK(vv[0] == ints{10, 20});
  CHECK(vv[2] == ints{30});

  // Inner iterators that are views themselves.
  CHECK(std2::to<std2::vector<int>>(views::transform(
      views::flat_map(vv.iter(), [](const std2::vector<int>^ w) safe { return views::reverse(w.iter()); }),
      [](const int^ x) safe -> int { return *x; })) == ints{20, 10, 30});

  std2::vector<std2::vector<int>> none{};
  CHECK_EQ(std2::count(views::flat_map(none.iter(), inner)), 0u);
}

void peekable() safe {
  std2::vector<int> v = numbers(3);
  auto p = views::peekable(v.iter());
  CHECK_EQ(**mut p.peek().or_panic(), 1);
  CHECK_EQ(**mut p.peek().or_panic(), 1);   // looking again doesn't step
  CHECK_EQ(*mut p.next().or_panic(), 1);
  CHECK_EQ(*mut p.next().or_panic(), 2);    // without a peek between
  CHECK(mut p.next_if(is_even).is_none());  // 3 isn't even, and stays
  CHECK_EQ(**mut p.peek().or_panic(), 3);
  CHECK_EQ(*mut p.next_if([](const int^ const^ x) safe -> bool { return **x == 3; }).or_panic(), 3);
  CHECK(mut p.peek().is_none());
  CHECK(mut p.next().is_none());
  CHECK(mut p.peek().is_none());

  // Grouping runs of equal items, the usual use.
  std2::vector<int> runs = ints{1, 1, 2, 3, 3, 3};
  auto q = views::peekable(runs.iter());
  std2::vector<int> lengths{};
  while (true) {
    std2::optional<const int^> first = mut q.next();
    if (first.is_none()) break;
    int value = *(rel first).or_panic();
    int n = 1;
    while (mut q.next_if([value](const int^ const^ x) safe -> bool { return **x == value; }).is_some()) ++n;
    mut lengths.push_back(n);
  }
  CHECK(lengths == ints{2, 1, 3});

  // Over mutable borrows: peek gives a shared look, next the mutable item.
  auto m = views::peekable(mut v.iter());
  CHECK_EQ(**mut m.peek().or_panic(), 1);
  *mut m.next().or_panic() = 7;
  CHECK_EQ(v[0], 7);
}

void scan() safe {
  std2::vector<int> v = numbers(5);
  auto running = [](int^ acc, const int^ x) safe -> std2::optional<int> {
    *acc += *x;
    return .some(*acc);
  };
  CHECK(std2::to<std2::vector<int>>(views::scan(v.iter(), 0, running)) == ints{1, 3, 6, 10, 15});
  // Ends at the first none, and stays ended.
  auto upto = views::scan(v.iter(), 0, [](int^ acc, const int^ x) safe -> std2::optional<int> {
    *acc += *x;
    if (*acc > 6) return .none;
    return .some(*acc);
  });
  CHECK(std2::to<std2::vector<int>>(views::by_ref(^upto)) == ints{1, 3, 6});
  CHECK(mut upto.next().is_none());
  // A state that owns memory.
  std2::vector<std2::string> words{};
  mut words.push_back(std2::string("a"));
  mut words.push_back(std2::string("b"));
  mut words.push_back(std2::string("c"));
  std2::vector<std2::string> prefixes = std2::to<std2::vector<std2::string>>(views::scan(words.iter(), std2::string(),
      [](std2::string^ acc, const std2::string^ w) safe -> std2::optional<std2::string> {
        acc.append(w.str());
        return .some(cpy *acc);
      }));
  CHECK_EQ(prefixes.size(), 3u);
  CHECK(prefixes[2] == sv("abc"));
}

// Compares by key only, so that items with equal keys can be told apart by
// tag.
struct keyed {
  int key;
  int tag;
};
impl keyed : std2::equal {
  bool eq(const self^, const keyed^ rhs) safe override { return self->key == rhs->key; }
};
impl keyed : std2::ordered {
  ordering cmp(const self^, const keyed^ rhs) safe override {
    if (self->key == rhs->key) return ordering::equal;
    return self->key < rhs->key ? ordering::less : ordering::greater;
  }
};

void finding() safe {
  std2::vector<int> v = ints{4, 7, 2, 7, 9};
  CHECK_EQ(*std2::find_if(v.iter(), [](const int^ const^ x) safe -> bool { return **x > 5; }).or_panic(), 7);
  CHECK(std2::find_if(v.iter(), [](const int^ const^ x) safe -> bool { return **x > 50; }).is_none());
  CHECK_EQ(std2::position(v.iter(), [](const int^ x) safe -> bool { return *x == 7; }).or_panic(), 1u);
  CHECK_EQ(std2::position(v.iter(), [](const int^ x) safe -> bool { return *x == 9; }).or_panic(), 4u);
  CHECK(std2::position(v.iter(), [](const int^ x) safe -> bool { return *x == 0; }).is_none());

  // find_if gives the borrow, which can be written through.
  *std2::find_if(mut v.iter(), [](const int^ const^ x) safe -> bool { return **x == 2; }).or_panic() = 20;
  CHECK(v == ints{4, 7, 20, 7, 9});

  CHECK_EQ(*std2::min(v.iter()).or_panic(), 4);
  CHECK_EQ(*std2::max(v.iter()).or_panic(), 20);
  std2::vector<int> empty{};
  CHECK(std2::min(empty.iter()).is_none());
  CHECK(std2::max(empty.iter()).is_none());

  // Of equal items, min gives the first and max the last.
  std2::vector<keyed> k{};
  mut k.push_back(keyed{2, 0});
  mut k.push_back(keyed{1, 1});
  mut k.push_back(keyed{3, 2});
  mut k.push_back(keyed{1, 3});
  mut k.push_back(keyed{3, 4});
  CHECK_EQ(std2::min(k.iter()).or_panic()->tag, 1);
  CHECK_EQ(std2::max(k.iter()).or_panic()->tag, 4);

  // Values, moved out of the vector.
  CHECK_EQ(std2::max((rel k).into_iter()).or_panic().tag, 4);
}

void arithmetic() safe {
  std2::vector<int> v = numbers(5);
  CHECK_EQ(std2::sum(v.iter()), 15);
  CHECK_EQ(std2::product(v.iter()), 120);
  std2::vector<int> empty{};
  CHECK_EQ(std2::sum(empty.iter()), 0);
  CHECK_EQ(std2::product(empty.iter()), 1);
  CHECK_EQ(std2::sum(views::transform(v.iter(), [](const int^ x) safe -> double { return *x * 0.5; })), 7.5);
  CHECK_EQ(std2::sum((rel v).into_iter()), 15);
  // The whole range is usable; only leaving it panics (views.panic.cpp).
  std2::vector<long long> big{};
  mut big.push_back(0x7ffffffffffffffeLL);
  mut big.push_back(1);
  CHECK_EQ(std2::sum(big.iter()), 0x7fffffffffffffffLL);
  std2::vector<unsigned> us{};
  mut us.push_back(4000000000u);
  mut us.push_back(294967295u);
  CHECK_EQ(std2::sum(us.iter()), 4294967295u);
}

void collecting() safe {
  std2::vector<int> v = ints{3, 1, 2, 3, 1};
  auto value = [](const int^ x) safe -> int { return *x; };

  CHECK(std2::to<std2::vector<int>>(views::transform(v.iter(), value)) == ints{3, 1, 2, 3, 1});

  // The element type from the items: a vector of borrows of v.
  std2::vector<const int^> borrows = std2::to<std2::vector>(v.iter());
  CHECK_EQ(borrows.size(), 5u);
  CHECK_EQ(*borrows[3], 3);

  std2::deque<int> d = std2::to<std2::deque>(views::transform(v.iter(), value));
  CHECK_EQ(d.size(), 5u);
  CHECK_EQ(d[0], 3);

  // Sets keep one of each key, in order for set.
  std2::set<int> s = std2::to<std2::set>(views::transform(v.iter(), value));
  CHECK_EQ(s.size(), 3u);
  CHECK_EQ(*std2::min(s.iter()).or_panic(), 1);
  std2::unordered_set<int> us = std2::to<std2::unordered_set<int>>(views::transform(v.iter(), value));
  CHECK_EQ(us.size(), 3u);
  CHECK(us.contains(^const 2));

  // Maps from pairs; for a repeated key the later value wins.
  auto entry = [](std2::pair<std::size_t, const int^> p) safe {
    return std2::pair<int, int>(*p.second, static_cast<int>(p.first));
  };
  std2::map<int, int> m = std2::to<std2::map>(views::transform(views::enumerate(v.iter()), entry));
  CHECK_EQ(m.size(), 3u);
  CHECK_EQ(*m.get(^const 3).or_panic(), 3);
  CHECK_EQ(*m.get(^const 1).or_panic(), 4);
  std2::unordered_map<int, int> um = std2::to<std2::unordered_map<int, int>>(views::transform(views::enumerate(v.iter()), entry));
  CHECK_EQ(um.size(), 3u);
  CHECK_EQ(*um.get(^const 2).or_panic(), 2);

  // Strings from characters and from views.
  std2::string from_chars = std2::to<std2::string>(views::transform(v.iter(),
      [](const int^ x) safe -> char32_t { return *x == 1 ? U'é' : char32_t('a' + *x); }));
  CHECK(from_chars == sv("décdé"));
  sv text = "x y z";
  CHECK(std2::to<std2::basic_string>(text.split(" ")) == sv("xyz"));
  CHECK(std2::to<std2::string>(std2::string_view("").split(" ")).empty());

  // Values moved in.
  std2::vector<std2::string> words{};
  mut words.push_back(std2::string("b"));
  mut words.push_back(std2::string("a"));
  std2::set<std2::string> sorted = std2::to<std2::set>((rel words).into_iter());
  CHECK(*std2::min(sorted.iter()).or_panic() == sv("a"));
}

int main() safe {
  reverse();
  take_and_drop_while();
  stride();
  join_and_flat_map();
  peekable();
  scan();
  finding();
  arithmetic();
  collecting();
  return 0;
}
