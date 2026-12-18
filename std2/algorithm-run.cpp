// std2 algorithms: swap, min, max, and on slices reverse, sort (by `<` or by
// a comparison), find, lower_bound and binary_search. Sorting moves elements
// bitwise, so it works on types that own memory and drops nothing.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s

#feature on safety
#include <std2.h>

void show(std2::string_view label, const std2::vector<int>^ v) safe {
  unsafe { printf("%.*s", (int)label.size(), label.data()); }
  for (std::size_t i = 0; i < v.size(); ++i) unsafe { printf(" %d", v[i]); }
  unsafe { printf("\n"); }
}

void pos(std2::string_view label, std2::optional<std::size_t> p) safe {
  long n = match(p) -> long { .some(i) => (long)i; .none => -1; };
  unsafe { printf("%.*s %ld\n", (int)label.size(), label.data(), n); }
}

int main() safe {
  int a = 1;
  int b = 2;
  std2::swap(^a, ^b);
  unsafe { printf("swap %d %d\n", a, b); }
  // CHECK: swap 2 1

  std2::string x("left");
  std2::string y("right");
  std2::swap(^x, ^y);
  unsafe { printf("swap strings %.*s %.*s\n", (int)x.size(), x.data(), (int)y.size(), y.data()); }
  // CHECK: swap strings right left

  unsafe { printf("min max %d %d %d %d\n", std2::min(3, 5), std2::max(3, 5), std2::min(-1, -1), std2::max(7, 2)); }
  // CHECK: min max 3 5 -1 7

  std2::vector<int> v{};
  // A fixed pseudo-random sequence with repeats.
  unsigned state = 12345;
  for (int i = 0; i < 200; ++i) {
    state = state * 1103515245u + 12345u;
    mut v.push_back((int)((state >> 16) % 50));
  }
  std2::sort(mut v.slice());
  bool sorted = true;
  for (std::size_t i = 1; i < v.size(); ++i)
    if (v[i] < v[i - 1]) sorted = false;
  unsafe { printf("sorted %d %zu\n", sorted, v.size()); }
  // CHECK: sorted 1 200

  std2::vector<int> w{};
  mut w.push_back(3);
  mut w.push_back(1);
  mut w.push_back(4);
  mut w.push_back(1);
  mut w.push_back(5);
  std2::sort(mut w.slice());
  show("sort", w);
  // CHECK: sort 1 1 3 4 5
  std2::sort(mut w.slice(), [](const int^ p, const int^ q) safe { return *q < *p; });
  show("sort descending", w);
  // CHECK: sort descending 5 4 3 1 1
  std2::reverse(mut w.slice());
  show("reverse", w);
  // CHECK: reverse 1 1 3 4 5

  int four = 4;
  int two = 2;
  int nine = 9;
  pos("find", std2::find(w.slice(), four));
  // CHECK: find 3
  pos("find missing", std2::find(w.slice(), two));
  // CHECK: find missing -1
  unsafe {
    printf("lower_bound %zu %zu %zu\n", std2::lower_bound(w.slice(), four),
           std2::lower_bound(w.slice(), two), std2::lower_bound(w.slice(), nine));
  }
  // CHECK: lower_bound 3 2 5
  unsafe { printf("binary_search %d %d\n", std2::binary_search(w.slice(), four), std2::binary_search(w.slice(), two)); }
  // CHECK: binary_search 1 0

  // Empty and one-element slices.
  std2::vector<int> e{};
  std2::sort(mut e.slice());
  std2::reverse(mut e.slice());
  mut e.push_back(1);
  std2::sort(mut e.slice());
  show("one", e);
  // CHECK: one 1

  std2::vector<std2::string> words{};
  mut words.push_back(std2::string("pear"));
  mut words.push_back(std2::string("apple"));
  mut words.push_back(std2::string("fig"));
  std2::sort(mut words.slice());
  unsafe {
    printf("words %.*s %.*s %.*s\n", (int)words[0].size(), words[0].data(),
           (int)words[1].size(), words[1].data(), (int)words[2].size(), words[2].data());
  }
  // CHECK: words apple fig pear
  return 0;
}
