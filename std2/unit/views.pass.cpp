// std2::views (transform, filter, enumerate, take, drop, zip, concat) and
// the consuming functions (fold_left, count, any_of, all_of, none_of,
// to_vector); iteration of deque, and of a map's keys and values; transform
// with a function that returns a borrow of its item; views over mutable
// borrows; by_ref.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;
namespace views = std2::views;

std2::vector<int> numbers(int n) safe {
  std2::vector<int> v{};
  for (int i = 1; i <= n; ++i) mut v.push_back(i);
  return rel v;
}

void adaptors() safe {
  std2::vector<int> v = numbers(6);

  // transform, in a ranged-for.
  int sum = 0;
  for (int x : views::transform(v.iter(), [](const int^ x) safe -> int { return *x * 10; }))
    sum += x;
  CHECK_EQ(sum, 210);

  // filter keeps the borrows.
  std2::vector<const int^> even =
      std2::to_vector(views::filter(v.iter(), [](const int^ const^ x) safe -> bool { return **x % 2 == 0; }));
  CHECK_EQ(even.size(), 3u);
  CHECK_EQ(*even[0], 2);
  CHECK_EQ(*even[2], 6);

  // Chained: the squares of the odd numbers.
  std2::vector<int> squares = std2::to_vector(views::transform(
      views::filter(v.iter(), [](const int^ const^ x) safe -> bool { return **x % 2 == 1; }),
      [](const int^ x) safe -> int { return *x * *x; }));
  CHECK_EQ(squares.size(), 3u);
  CHECK_EQ(squares[0], 1);
  CHECK_EQ(squares[1], 9);
  CHECK_EQ(squares[2], 25);

  // enumerate.
  std::size_t positions = 0;
  for (std2::pair<std::size_t, const int^> p : views::enumerate(v.iter())) {
    CHECK_EQ(static_cast<int>(p.first) + 1, *p.second);
    positions += p.first;
  }
  CHECK_EQ(positions, 15u);

  // take and drop.
  CHECK_EQ(std2::count(views::take(v.iter(), 4)), 4u);
  CHECK_EQ(std2::count(views::take(v.iter(), 100)), 6u);
  CHECK_EQ(std2::count(views::take(v.iter(), 0)), 0u);
  CHECK_EQ(std2::count(views::drop(v.iter(), 2)), 4u);
  CHECK_EQ(std2::count(views::drop(v.iter(), 100)), 0u);
  std2::vector<const int^> middle = std2::to_vector(views::take(views::drop(v.iter(), 1), 2));
  CHECK_EQ(middle.size(), 2u);
  CHECK_EQ(*middle[0], 2);
  CHECK_EQ(*middle[1], 3);
}

void consumers() safe {
  std2::vector<int> v = numbers(5);
  int total = std2::fold_left(v.iter(), 0, [](int acc, const int^ x) safe -> int { return acc + *x; });
  CHECK_EQ(total, 15);
  std2::string joined = std2::fold_left(v.iter(), std2::string(),
      [](std2::string acc, const int^ x) safe -> std2::string {
        mut acc.append(std2::to_string(*x).str());
        return rel acc;
      });
  CHECK(joined.str() == sv("12345"));

  CHECK(std2::any_of(v.iter(), [](const int^ x) safe -> bool { return *x == 3; }));
  CHECK(!std2::any_of(v.iter(), [](const int^ x) safe -> bool { return *x == 9; }));
  CHECK(std2::all_of(v.iter(), [](const int^ x) safe -> bool { return *x > 0; }));
  CHECK(!std2::all_of(v.iter(), [](const int^ x) safe -> bool { return *x > 1; }));
  CHECK(std2::none_of(v.iter(), [](const int^ x) safe -> bool { return *x > 5; }));

  std2::vector<int> empty{};
  CHECK_EQ(std2::count(empty.iter()), 0u);
  CHECK(std2::all_of(empty.iter(), [](const int^ x) safe -> bool { return false; }));
  CHECK(!std2::any_of(empty.iter(), [](const int^ x) safe -> bool { return true; }));

  // Over a string's pieces and characters.
  CHECK_EQ(std2::count(sv("a,b,c").split(sv(","))), 3u);
  std2::vector<std2::string> upper = std2::to_vector(views::transform(
      sv("ab,cd").split(sv(",")),
      [](sv piece) safe -> std2::string { std2::string s(piece); return s.to_upper(); }));
  CHECK_EQ(upper.size(), 2u);
  CHECK(upper[1].str() == sv("CD"));
}

void containers() safe {
  std2::deque<std2::string> d{};
  mut d.push_back(std2::string("b"));
  mut d.push_back(std2::string("c"));
  mut d.push_front(std2::string("a"));
  std2::string all{};
  for (const std2::string^ s : d.iter()) mut all.append(s.str());
  CHECK(all.str() == sv("abc"));
  CHECK_EQ(std2::count(d.iter()), 3u);

  std2::map<int, std2::string> m{};
  mut m.insert(2, std2::string("two"));
  mut m.insert(1, std2::string("one"));
  mut m.insert(3, std2::string("three"));
  int keys = 0;
  for (const int^ k : m.keys()) keys = keys * 10 + *k;
  CHECK_EQ(keys, 123);
  std2::string values{};
  for (const std2::string^ v : m.values()) mut values.append(v.str());
  CHECK(values.str() == sv("onetwothree"));
  CHECK_EQ(std2::count(m.keys()), 3u);

  std2::unordered_map<int, int> um{};
  for (int i = 1; i <= 10; ++i) mut um.insert(i, i * i);
  int key_sum = std2::fold_left(um.keys(), 0, [](int acc, const int^ k) safe -> int { return acc + *k; });
  CHECK_EQ(key_sum, 55);
}

void two_sources() safe {
  std2::vector<int> v = numbers(4);
  std2::vector<int> w = numbers(3);

  // zip pairs items and stops at the shorter source.
  int dot = 0;
  std::size_t pairs = 0;
  for (std2::pair<const int^, const int^> p : views::zip(v.iter(), w.iter())) {
    dot += *p.first * *p.second;
    ++pairs;
  }
  CHECK_EQ(pairs, 3u);
  CHECK_EQ(dot, 14);
  CHECK_EQ(std2::count(views::zip(w.iter(), v.iter())), 3u);

  // The borrows of both sources outlive the adaptor.
  std2::vector<std2::pair<const int^, const int^>> kept =
      std2::to_vector(views::zip(v.iter(), w.iter()));
  CHECK_EQ(kept.size(), 3u);
  CHECK_EQ(*kept[2].first + *kept[2].second, 6);

  // zip of sources with different item types.
  std2::vector<std2::string> names{};
  mut names.push_back(std2::string("a"));
  mut names.push_back(std2::string("bc"));
  std::size_t total = 0;
  for (std2::pair<const int^, const std2::string^> p : views::zip(v.iter(), names.iter()))
    total += static_cast<std::size_t>(*p.first) * p.second->size();
  CHECK_EQ(total, 5u);

  // concat runs the first source, then the second.
  std2::vector<int> joined = std2::to_vector(views::transform(
      views::concat(v.iter(), w.iter()), [](const int^ x) safe -> int { return *x; }));
  CHECK_EQ(joined.size(), 7u);
  CHECK_EQ(joined[3], 4);
  CHECK_EQ(joined[4], 1);
  CHECK_EQ(joined[6], 3);

  std2::vector<int> none{};
  CHECK_EQ(std2::count(views::concat(none.iter(), w.iter())), 3u);
  CHECK_EQ(std2::count(views::concat(w.iter(), none.iter())), 3u);
  CHECK_EQ(std2::count(views::concat(none.iter(), none.iter())), 0u);
  CHECK_EQ(std2::count(views::zip(none.iter(), w.iter())), 0u);
}

struct point { int x; int y; };

const int^ y_of(const point^ p) safe { return ^const p->y; }

int^ x_of(point^ p) safe { return ^p->x; }

// transform's function may return a borrow of its item, which lives as long
// as the source's items do (Rust's map with a projection).
void projections() safe {
  std2::vector<point> ps{};
  mut ps.push_back(point{1, 10});
  mut ps.push_back(point{2, 20});

  int ys = 0;
  for (const int^ y : views::transform(ps.iter(), y_of)) ys += *y;
  CHECK_EQ(ys, 30);

  // The borrows outlive the adaptor.
  std2::vector<const int^> kept = std2::to_vector(
      views::transform(ps.iter(), [](const point^ p) safe -> const int^ { return ^const p->y; }));
  CHECK_EQ(*kept[1], 20);

  // Through mutable borrows: the items write into the vector.
  for (int^ x : views::transform(mut ps.iter(), x_of)) *x *= 100;
  CHECK_EQ(ps[0].x, 100);
  CHECK_EQ(ps[1].x, 200);
}

// A view over mutable borrows can't be copied, so a named one is iterated
// by relocating it, or through views::by_ref, which leaves the rest of the
// items in it.
void mutable_views() safe {
  std2::vector<int> v = numbers(6);
  auto evens = views::filter(mut v.iter(), [](int^ const^ x) safe -> bool { return **x % 2 == 0; });
  for (int^ x : views::by_ref(^evens)) {
    *x = 0;
    break;
  }
  int rest = 0;
  for (int^ x : rel evens) {
    rest += *x;
    *x = -1;
  }
  CHECK_EQ(rest, 10);
  CHECK_EQ(v[1], 0);
  CHECK_EQ(v[3], -1);
  CHECK_EQ(v[5], -1);
  CHECK_EQ(v[0], 1);

  // by_ref over a slice iterator, which is stepped further afterwards.
  auto it = v.iter();
  CHECK_EQ(std2::count(views::take(views::by_ref(^it), 2)), 2u);
  CHECK_EQ(std2::count(rel it), 4u);

  // A view over shared borrows is copied: each loop runs from the start.
  auto doubled = views::transform(v.iter(), [](const int^ x) safe -> int { return *x * 2; });
  int a = 0, b = 0;
  for (int x : doubled) a += x;
  for (int x : doubled) b += x;
  CHECK_EQ(a, b);
}

int main() safe {
  adaptors();
  projections();
  mutable_views();
  two_sources();
  consumers();
  containers();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
