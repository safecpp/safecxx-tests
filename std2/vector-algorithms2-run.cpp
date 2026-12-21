// More of std2: vector's range operations (erase, insert_range, append,
// shrink_to_fit, with_capacity, retain, dedup), slice algorithms
// (stable_sort, upper_bound, rotate, min_element, max_element, partition),
// clamp, exchange, and `==` with filter / or_else on optional and expected.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t erase 2>&1 | FileCheck %s --check-prefix=ERASE
// RUN: not --crash %t rotate 2>&1 | FileCheck %s --check-prefix=ROTATE
// RUN: not --crash %t clamp 2>&1 | FileCheck %s --check-prefix=CLAMP

#feature on safety
#include <std2.h>

struct Noisy {
  int id;
  explicit Noisy(int i) safe : id(i) { }
  Noisy(Noisy const^ rhs) safe : id(rhs->id + 100) { }
  ~Noisy() safe { unsafe { printf("drop %d\n", id); } }
  bool operator==(self const^, Noisy const^ rhs) safe { return self->id / 10 == rhs->id / 10; }
};

// Ordered by key only, so a stable sort must keep the tags in order.
struct Tagged {
  int key;
  int tag;
  bool operator<(self const^, Tagged const^ rhs) safe { return self->key < rhs->key; }
};

void show(std2::string_view label, const std2::vector<int>^ v) safe {
  unsafe { printf("%.*s", (int)label.size(), label.data()); }
  for (std::size_t i = 0; i < v.size(); ++i) unsafe { printf(" %d", v[i]); }
  unsafe { printf("\n"); }
}

long at(std2::optional<std::size_t> p) safe {
  return match(p) -> long { .some(i) => (long)i; .none => -1; };
}

int main(int argc, char** argv) safe {
  unsafe { char mode = argc > 1 ? argv[1][0] : ' '; }

  std2::vector<int> v = std2::vector<int>::with_capacity(16);
  unsafe { printf("with_capacity %zu %d\n", v.size(), v.capacity() >= 16); }
  // CHECK: with_capacity 0 1
  for (int i = 0; i < 8; ++i) mut v.push_back(i);
  mut v.erase(2, 5);
  show("erase", v);
  // CHECK: erase 0 1 5 6 7
  mut v.erase(3, 3);
  mut v.erase(4, 5);
  show("erase end", v);
  // CHECK: erase end 0 1 5 6
  std2::vector<int> extra{};
  mut extra.push_back(40);
  mut extra.push_back(41);
  mut v.insert_range(1, extra.slice());
  mut v.insert_range(v.size(), extra.slice());
  mut v.insert_range(0, std2::subslice(extra.slice(), 0, 0));
  show("insert_range", v);
  // CHECK: insert_range 0 40 41 1 5 6 40 41
  mut v.append(rel extra);
  mut v.append(std2::vector<int>{});
  show("append", v);
  // CHECK: append 0 40 41 1 5 6 40 41 40 41
  mut v.shrink_to_fit();
  unsafe { printf("shrink %zu %zu\n", v.size(), v.capacity()); }
  // CHECK: shrink 10 10
  mut v.retain([](const int^ x) safe { return *x != 40; });
  show("retain", v);
  // CHECK: retain 0 41 1 5 6 41 41
  mut v.dedup();
  show("dedup", v);
  // CHECK: dedup 0 41 1 5 6 41
  mut v.clear();
  mut v.shrink_to_fit();
  mut v.dedup();
  mut v.retain([](const int^ x) safe { return true; });
  unsafe { printf("emptied %zu %zu\n", v.size(), v.capacity()); }
  // CHECK: emptied 0 0
  if (mode == 'e') {
    // ERASE: vector erase range is out-of-bounds
    mut v.erase(0, 1);
  }

  // Elements removed are dropped once, in order.
  {
    std2::vector<Noisy> n{};
    for (int i = 1; i <= 6; ++i) mut n.push_back(Noisy(i * 10));
    unsafe { printf("erasing\n"); }
    mut n.erase(1, 3);
    // CHECK: erasing
    // CHECK-NEXT: drop 20
    // CHECK-NEXT: drop 30
    unsafe { printf("retaining\n"); }
    mut n.retain([](const Noisy^ x) safe { return x->id != 50; });
    // CHECK-NEXT: retaining
    // CHECK-NEXT: drop 50
    mut n.push_back(Noisy(61));
    mut n.push_back(Noisy(65));
    mut n.push_back(Noisy(70));
    unsafe { printf("dedup\n"); }
    mut n.dedup();
    // CHECK-NEXT: dedup
    // CHECK-NEXT: drop 61
    // CHECK-NEXT: drop 65
    unsafe { printf("left %zu %d %d %d %d\n", n.size(), n[0].id, n[1].id, n[2].id, n[3].id); }
    // CHECK-NEXT: left 4 10 40 60 70
    std2::vector<Noisy> more{};
    mut more.push_back(Noisy(80));
    mut n.insert_range(1, more.slice());
    mut n.append(rel more);
    unsafe { printf("grown %zu %d %d\n", n.size(), n[1].id, n[5].id); }
    // CHECK-NEXT: grown 6 180 80
  }
  // CHECK-NEXT: drop 10
  // CHECK-NEXT: drop 180
  // CHECK-NEXT: drop 40
  // CHECK-NEXT: drop 60
  // CHECK-NEXT: drop 70
  // CHECK-NEXT: drop 80

  // Algorithms.
  std2::vector<Tagged> t{};
  int keys[8] = {3, 1, 3, 2, 1, 3, 2, 1};
  for (int i = 0; i < 8; ++i) unsafe { mut t.push_back(Tagged{keys[i], i}); }
  std2::stable_sort(mut t.slice());
  for (std::size_t i = 0; i < t.size(); ++i) unsafe { printf("%d:%d ", t[i].key, t[i].tag); }
  unsafe { printf("\n"); }
  // CHECK: 1:1 1:4 1:7 2:3 2:6 3:0 3:2 3:5
  std2::stable_sort(mut t.slice(), [](const Tagged^ a, const Tagged^ b) safe { return b->key < a->key; });
  for (std::size_t i = 0; i < t.size(); ++i) unsafe { printf("%d:%d ", t[i].key, t[i].tag); }
  unsafe { printf("\n"); }
  // CHECK: 3:0 3:2 3:5 2:3 2:6 1:1 1:4 1:7

  std2::vector<int> w{};
  for (int x : keys) mut w.push_back(x);
  unsafe { printf("min max %ld %ld %ld\n", at(std2::min_element(w.slice())), at(std2::max_element(w.slice())), at(std2::min_element(v.slice()))); }
  // CHECK: min max 1 0 -1
  std2::rotate(mut w.slice(), 3);
  show("rotate", w);
  // CHECK: rotate 2 1 3 2 1 3 1 3
  std2::rotate(mut w.slice(), 0);
  std2::rotate(mut w.slice(), 8);
  std::size_t ones = std2::partition(mut w.slice(), [](const int^ x) safe { return *x == 1; });
  unsafe { printf("partition %zu %d %d %d %d\n", ones, w[0], w[1], w[2], w[3] != 1); }
  // CHECK: partition 3 1 1 1 1
  std2::sort(mut w.slice());
  int two = 2;
  int nine = 9;
  int zero = 0;
  unsafe { printf("upper_bound %zu %zu %zu\n", std2::upper_bound(w.slice(), two), std2::upper_bound(w.slice(), nine), std2::upper_bound(w.slice(), zero)); }
  // CHECK: upper_bound 5 8 0
  if (mode == 'r') {
    // ROTATE: rotate position is out-of-bounds
    std2::rotate(mut w.slice(), 9);
  }

  unsafe { printf("clamp %d %d %d\n", std2::clamp(5, 1, 3), std2::clamp(-5, 1, 3), std2::clamp(2, 1, 3)); }
  // CHECK: clamp 3 1 2
  if (mode == 'c') {
    // CLAMP: clamp with bounds in the wrong order
    unsafe { printf("%d\n", std2::clamp(2, 3, 1)); }
  }
  std2::string name("old");
  std2::string was = std2::exchange(^name, std2::string("new"));
  unsafe { printf("exchange %.*s %.*s\n", (int)was.size(), was.data(), (int)name.size(), name.data()); }
  // CHECK: exchange old new

  // optional and expected
  std2::optional<int> five = .some(5);
  std2::optional<int> none = .none;
  std2::optional<int> also_five = .some(5);
  std2::optional<int> six = .some(6);
  unsafe { printf("optional eq %d %d %d %d %d\n", five == also_five, five == six, five == none, none == none, five != six); }
  // CHECK: optional eq 1 0 0 1 1
  auto kept = (cpy five).filter([](const int^ x) safe { return *x > 3; });
  auto gone = (cpy five).filter([](const int^ x) safe { return *x > 7; });
  auto filled = (cpy none).or_else([]() safe -> std2::optional<int> { return .some(9); });
  auto same = (cpy five).or_else([]() safe -> std2::optional<int> { return .some(9); });
  unsafe { printf("filter or_else %d %d %d %d\n", kept == five, gone.is_none(), (rel filled).or_panic(), (rel same).or_panic()); }
  // CHECK: filter or_else 1 1 9 5
  using result = std2::expected<int, std2::string>;
  result ok1 = .ok(1);
  result ok1b = .ok(1);
  result ok2 = .ok(2);
  result bad = .err(std2::string("no"));
  result bad2 = .err(std2::string("no"));
  result bad3 = .err(std2::string("other"));
  unsafe { printf("expected eq %d %d %d %d %d\n", ok1 == ok1b, ok1 == ok2, ok1 == bad, bad == bad2, bad == bad3); }
  // CHECK: expected eq 1 0 0 1 0
  unsafe { printf("end\n"); }
  // CHECK: end
  // CHECK-NOT: drop
  return 0;
}
