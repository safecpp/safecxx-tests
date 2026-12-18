// The functions that call a callable more than once (vector::retain, sort,
// stable_sort, partition, map::for_each) take a closure that changes
// something through a capture: such a closure is 'mutable', and they call it
// through a mutable borrow. A closure with a const call operator still works.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void counting() safe {
  std2::vector<int> v{};
  mut v.push_back(3);
  mut v.push_back(9);
  mut v.push_back(1);
  mut v.push_back(2);

  int seen = 0;
  mut v.retain([c = ^mut seen](const int^ e) mutable safe {
    *c += 1;
    return *e != 9;
  });
  CHECK_EQ(seen, 4);
  CHECK_EQ(v.size(), 3u);

  int compared = 0;
  std2::sort(mut v.slice(), [c = ^mut compared](const int^ a, const int^ b) mutable safe {
    *c += 1;
    return *a < *b;
  });
  CHECK(compared > 0);
  CHECK_EQ(v[0], 1);
  CHECK_EQ(v[2], 3);

  int compared_stable = 0;
  std2::stable_sort(mut v.slice(), [c = ^mut compared_stable](const int^ a, const int^ b) mutable safe {
    *c += 1;
    return *b < *a;
  });
  CHECK(compared_stable > 0);
  CHECK_EQ(v[0], 3);

  int tested = 0;
  std::size_t small = std2::partition(mut v.slice(), [c = ^mut tested](const int^ e) mutable safe {
    *c += 1;
    return *e < 2;
  });
  CHECK_EQ(tested, 3);
  CHECK_EQ(small, 1u);

  std2::map<int, int> m{};
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  int total = 0;
  mut m.for_each([t = ^mut total](const int^ key, int^ value) mutable safe {
    *t += *key + *value;
  });
  CHECK_EQ(total, 33);
}

void const_call_operator() safe {
  std2::vector<int> v{};
  mut v.push_back(2);
  mut v.push_back(1);
  mut v.retain([](const int^ e) safe { return *e != 9; });
  std2::sort(mut v.slice(), [](const int^ a, const int^ b) safe { return *a < *b; });
  CHECK_EQ(v[0], 1);
  CHECK_EQ(std2::partition(mut v.slice(), [](const int^ e) safe { return *e < 2; }), 1u);
}

int main() safe {
  counting();
  const_call_operator();
  return 0;
}
