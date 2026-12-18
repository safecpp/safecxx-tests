// std2::vector additions: front, back, contains, truncate, resize,
// and append_range. Elements removed by truncate and resize are dropped
// in order, once each.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t empty 2>&1 | FileCheck %s --check-prefix=EMPTY

#feature on safety
#include <std2.h>

struct Noisy {
  int id;
  explicit Noisy(int i) safe : id(i) { }
  Noisy(Noisy const^ rhs) safe : id(rhs->id + 100) { }
  ~Noisy() safe { unsafe { printf("drop %d\n", id); } }
};

void show(std2::string_view label, const std2::vector<int>^ v) safe {
  unsafe { printf("%.*s", (int)label.size(), label.data()); }
  for (std::size_t i = 0; i < v.size(); ++i) unsafe { printf(" %d", v[i]); }
  unsafe { printf("\n"); }
}

int main(int argc, char** argv) safe {
  std2::vector<int> v{};
  if (argc > 1) {
    // EMPTY: back of an empty vector
    unsafe { printf("%d\n", *v.back()); }
  }

  mut v.push_back(1);
  mut v.push_back(2);
  mut v.push_back(3);
  unsafe { printf("ends %d %d\n", *v.front(), *v.back()); }
  // CHECK: ends 1 3
  *mut v.front() = 10;
  *mut v.back() = 30;
  show("written", v);
  // CHECK: written 10 2 30

  int two = 2;
  int nine = 9;
  unsafe { printf("contains %d %d\n", v.contains(two), v.contains(nine)); }
  // CHECK: contains 1 0

  mut v.resize(5, 7);
  show("resize up", v);
  // CHECK: resize up 10 2 30 7 7
  mut v.resize(2, 0);
  show("resize down", v);
  // CHECK: resize down 10 2
  mut v.truncate(9);
  mut v.truncate(1);
  show("truncate", v);
  // CHECK: truncate 10

  std2::vector<int> more{};
  mut more.push_back(4);
  mut more.push_back(5);
  mut v.append_range(more.slice());
  show("append_range", v);
  // CHECK: append_range 10 4 5
  std2::vector<int> same = cpy v;
  unsafe { printf("ne %d %d\n", v != more, v != same); }
  // CHECK: ne 1 0

  std2::vector<Noisy> n{};
  mut n.push_back(Noisy(1));
  mut n.push_back(Noisy(2));
  mut n.push_back(Noisy(3));
  unsafe { printf("truncating\n"); }
  mut n.truncate(1);
  // CHECK: truncating
  // CHECK-NEXT: drop 2
  // CHECK-NEXT: drop 3
  unsafe { printf("resizing\n"); }
  // The value is copied for every new element but the last, which takes it.
  mut n.resize(3, Noisy(5));
  unsafe { printf("ids %d %d %d\n", n[0].id, n[1].id, n[2].id); }
  // CHECK: resizing
  // CHECK-NEXT: ids 1 105 5
  unsafe { printf("shrinking\n"); }
  mut n.resize(2, Noisy(8));
  // CHECK: shrinking
  // CHECK-NEXT: drop 5
  // CHECK-NEXT: drop 8
  unsafe { printf("end\n"); }
  // CHECK: end
  // CHECK-NEXT: drop 1
  // CHECK-NEXT: drop 105
  // CHECK-NOT: drop
  return 0;
}
