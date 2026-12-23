// The slice algorithms is_sorted, nth_element, partial_sort, sort_by_key,
// stable_sort_by_key, stable_partition, swap_ranges, merge, search, mismatch,
// partition_point and equal_range, the searches with a comparison and by key,
// and min_by_key and max_by_key.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -lm -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace views = std2::views;

struct person {
  std2::string name;
  int age;
  person(std2::string_view n, int a) safe : name(n), age(a) { }
};

bool greater(const int^ a, const int^ b) safe { return *a > *b; }

std2::vector<int> numbers(int n, int kinds, std2::random_engine^ rng) safe {
  std2::vector<int> v{};
  for (int i = 0; i < n; ++i) mut v.push_back(rng.uniform(0, kinds - 1));
  return rel v;
}

// Every position of nth_element and every count of partial_sort agrees with
// a full sort, with few and with many equal elements.
void selection() safe {
  std2::random_engine rng(1);
  for (int kinds : views::iota(1, 40)) {
    int n = 1 + kinds % 23;
    std2::vector<int> original = numbers(n, kinds, ^rng);
    std2::vector<int> sorted = cpy original;
    std2::sort((mut sorted).slice());
    std2::vector<int> down = cpy original;
    std2::sort((mut down).slice(), greater);
    CHECK(std2::is_sorted(sorted.slice()));
    CHECK(std2::is_sorted(down.slice(), greater));
    for (std::size_t i = 0; i < original.size(); ++i) {
      std2::vector<int> v = cpy original;
      std2::nth_element((mut v).slice(), i);
      CHECK_EQ(v[i], sorted[i]);
      for (std::size_t j = 0; j < v.size(); ++j)
        CHECK(j < i ? v[j] <= v[i] : v[j] >= v[i]);
      std2::sort((mut v).slice());
      CHECK(std2::equal_elements(v.slice(), sorted.slice()));

      std2::vector<int> w = cpy original;
      std2::nth_element((mut w).slice(), i, greater);
      CHECK_EQ(w[i], down[i]);
    }
    for (std::size_t count = 0; count <= original.size(); ++count) {
      std2::vector<int> v = cpy original;
      std2::partial_sort((mut v).slice(), count);
      CHECK(std2::starts_with(sorted.slice(), std2::subslice(v.slice(), 0, count)));
      std2::sort((mut v).slice());
      CHECK(std2::equal_elements(v.slice(), sorted.slice()));

      std2::vector<int> w = cpy original;
      std2::partial_sort((mut w).slice(), count, greater);
      CHECK(std2::starts_with(down.slice(), std2::subslice(w.slice(), 0, count)));
    }
  }
}

// Large and in a bad order for a simple quickselect, and with a comparison
// that contradicts itself: no index leaves the slice (AddressSanitizer).
void hard_selection() safe {
  std2::vector<int> v{};
  for (int i : views::iota(0, 100000)) mut v.push_back(i % 2 == 0 ? i : 100000 - i);
  std2::nth_element((mut v).slice(), 50000);
  CHECK_EQ(v[50000], 50000);
  std2::vector<int> same{};
  mut same.resize(100000, 3);
  std2::nth_element((mut same).slice(), 99999);
  CHECK_EQ(same[99999], 3);

  auto always = [](const int^, const int^) safe { return true; };
  auto random = [n = 0](const int^, const int^) mutable safe { n = (n * 13 + 7) % 101; return n % 2 == 0; };
  std2::nth_element((mut v).slice(), 777, always);
  std2::nth_element((mut v).slice(), 777, random);
  std2::partial_sort((mut v).slice(), 777, always);
  std2::partial_sort((mut v).slice(), 777, random);
}

std2::vector<person> people() safe {
  std2::vector<person> v{};
  mut v.push_back(person("dora", 30));
  mut v.push_back(person("ann", 25));
  mut v.push_back(person("carl", 30));
  mut v.push_back(person("bob", 25));
  return rel v;
}

std2::string names(const [person; dyn]^ s) safe {
  std2::string out{};
  for (const person^ p : s) mut out.append(p->name.str());
  return rel out;
}

void by_key() safe {
  auto age = [](const person^ p) safe { return p->age; };
  // A key that borrows from the element.
  auto name = [](const person^ p) safe -> const std2::string^ { return ^p->name; };

  std2::vector<person> v = people();
  std2::sort_by_key((mut v).slice(), name);
  CHECK(names(v.slice()).str() == "annbobcarldora");
  std2::string carl("carl");
  CHECK_EQ(std2::lower_bound_by_key(v.slice(), ^const carl, name), 2u);
  CHECK_EQ(std2::upper_bound_by_key(v.slice(), ^const carl, name), 3u);

  std2::vector<person> w = people();
  std2::stable_sort_by_key((mut w).slice(), age);
  CHECK(names(w.slice()).str() == "annbobdoracarl");
  int thirty = 30;
  int forty = 40;
  CHECK_EQ(std2::lower_bound_by_key(w.slice(), ^const thirty, age), 2u);
  CHECK_EQ(std2::upper_bound_by_key(w.slice(), ^const thirty, age), 4u);
  CHECK_EQ(std2::lower_bound_by_key(w.slice(), ^const forty, age), 4u);

  // The first of the least and the last of the greatest.
  std2::vector<person> u = people();
  auto item_age = [](const person^ const^ p) safe { return (*p)->age; };
  CHECK(std2::min_by_key(u.iter(), item_age).or_panic()->name.str() == "ann");
  CHECK(std2::max_by_key(u.iter(), item_age).or_panic()->name.str() == "carl");
  std2::vector<int> none{};
  CHECK(std2::min_by_key(none.iter(), [](const int^ const^ x) safe { return **x; }).is_none());
  CHECK(std2::max_by_key(none.iter(), [](const int^ const^ x) safe { return **x; }).is_none());
}

void rearranging() safe {
  std2::vector<person> v = people();
  std::size_t n = std2::stable_partition((mut v).slice(),
                                         [](const person^ p) safe { return p->age == 25; });
  CHECK_EQ(n, 2u);
  CHECK(names(v.slice()).str() == "annbobdoracarl");
  std2::vector<int> none{};
  CHECK_EQ(std2::stable_partition((mut none).slice(), [](const int^) safe { return true; }), 0u);

  std2::vector<person> w{};
  for (int i : views::iota(0, 4)) mut w.push_back(person("x", i));
  std2::swap_ranges((mut v).slice(), (mut w).slice());
  CHECK(names(v.slice()).str() == "xxxx");
  CHECK(names(w.slice()).str() == "annbobdoracarl");
  std2::vector<int> empty{};
  std2::swap_ranges((mut none).slice(), (mut empty).slice());

  std2::vector<int> a{1, 3, 5};
  std2::vector<int> b{2, 3, 4, 9};
  std2::vector<int> all{1, 2, 3, 3, 4, 5, 9};
  CHECK(std2::equal_elements(std2::merge(a.slice(), b.slice()).slice(), all.slice()));
  CHECK(std2::equal_elements(std2::merge(a.slice(), none.slice()).slice(), a.slice()));
  CHECK(std2::equal_elements(std2::merge(none.slice(), b.slice()).slice(), b.slice()));
  // Of equivalent elements, those of the first slice come first.
  auto tens = [](const int^ x, const int^ y) safe { return *x / 10 < *y / 10; };
  std2::vector<int> c{15, 25};
  std2::vector<int> d{11, 21};
  std2::vector<int> cd{15, 11, 25, 21};
  CHECK(std2::equal_elements(std2::merge(c.slice(), d.slice(), tens).slice(), cd.slice()));
}

void searching() safe {
  std2::vector<int> v{1, 2, 1, 2, 3, 1};
  std2::vector<int> part{1, 2, 3};
  std2::vector<int> other{2, 2};
  std2::vector<int> none{};
  CHECK_EQ(std2::search(v.slice(), part.slice()).or_panic(), 2u);
  CHECK(std2::search(v.slice(), other.slice()).is_none());
  CHECK(std2::search(part.slice(), v.slice()).is_none());
  CHECK_EQ(std2::search(v.slice(), none.slice()).or_panic(), 0u);
  CHECK_EQ(std2::search(none.slice(), none.slice()).or_panic(), 0u);
  CHECK_EQ(std2::mismatch(v.slice(), part.slice()).or_panic(), 2u);
  CHECK_EQ(std2::mismatch(v.slice(), none.slice()).or_panic(), 0u);
  CHECK(std2::mismatch(v.slice(), v.slice()).is_none());
  CHECK_EQ(std2::mismatch(part.slice(), std2::subslice(part.slice(), 0, 2)).or_panic(), 2u);

  // Every search agrees with counting, up and down.
  std2::random_engine rng(2);
  for (int n : views::iota(0, 30)) {
    std2::vector<int> up = numbers(n, 6, ^rng);
    std2::sort((mut up).slice());
    std2::vector<int> down = cpy up;
    std2::reverse((mut down).slice());
    for (int x : views::iota(-1, 7)) {
      std::size_t less = 0;
      std::size_t same = 0;
      for (int const^ e : up) {
        if (*e < x) ++less;
        if (*e == x) ++same;
      }
      std::size_t more = up.size() - less - same;
      auto r = std2::equal_range(up.slice(), x);
      CHECK_EQ(r.first, less);
      CHECK_EQ(r.second, less + same);
      auto s = std2::equal_range(down.slice(), x, greater);
      CHECK_EQ(s.first, more);
      CHECK_EQ(s.second, more + same);
      CHECK_EQ(std2::lower_bound(down.slice(), x, greater), more);
      CHECK_EQ(std2::upper_bound(down.slice(), x, greater), more + same);
      CHECK(std2::binary_search(down.slice(), x, greater) == (same != 0));
      CHECK_EQ(std2::partition_point(up.slice(), [x](const int^ e) safe { return *e < x; }), less);
    }
  }
}

int main() safe {
  selection();
  hard_selection();
  by_key();
  rearranging();
  searching();
}
