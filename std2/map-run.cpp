// std2::map is an ordered map (Rust's BTreeMap) kept as a sorted vector:
// insert returns the replaced value, get/get_mut/remove/contains_key look a
// key up, and iteration is in key order. Also vector::insert/remove and the
// string orderings the map's keys use.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s

#feature on safety
#include <std2.h>

int sum_values(const std2::map<int, int>^ m) safe {
  int total = 0;
  for (const std2::map_entry<int, int>^ e : m.iter())
    total += e.value;
  return total;
}

int main() safe {
  // vector::insert / remove keep order and move the later elements.
  std2::vector<int> v{};
  mut v.push_back(1);
  mut v.push_back(3);
  mut v.insert(1, 2);
  mut v.insert(3, 4);
  mut v.insert(0, 0);
  int removed = mut v.remove(2);
  unsafe { printf("vector %d %d %d %d removed %d size %zu\n", v[0], v[1], v[2], v[3], removed, v.size()); }
  // CHECK: vector 0 1 3 4 removed 2 size 4

  // Strings order by their code units, unsigned.
  std2::string a("apple");
  std2::string b("apricot");
  std2::string c("\xc3\xa9");
  std2::string d("z");
  std2::string a2("apple");
  unsafe { printf("order %d %d %d %d %d\n", a < b, b < a, d < c, a == a2, a.compare(b)); }
  // CHECK: order 1 0 1 1 -1

  std2::map<int, int> m{};
  mut m.insert(5, 50);
  mut m.insert(1, 10);
  mut m.insert(3, 30);
  std2::optional<int> old = mut m.insert(3, 33);
  int was = match(old) -> int { .some(x) => x; .none => -1; };
  std2::optional<int> fresh = mut m.insert(4, 40);
  int fresh_was = match(fresh) -> int { .some(x) => x; .none => -1; };
  unsafe { printf("insert old %d new %d size %zu\n", was, fresh_was, m.size()); }
  // CHECK: insert old 30 new -1 size 4

  for (const std2::map_entry<int, int>^ e : m.iter())
    unsafe { printf("entry %d=%d\n", e.key, e.value); }
  // CHECK-NEXT: entry 1=10
  // CHECK-NEXT: entry 3=33
  // CHECK-NEXT: entry 4=40
  // CHECK-NEXT: entry 5=50

  int k3 = 3;
  int k9 = 9;
  int got = match(m.get(k3)) -> int { .some(x) => *x; .none => -1; };
  int missing = match(m.get(k9)) -> int { .some(x) => *x; .none => -1; };
  unsafe { printf("get %d %d contains %d %d\n", got, missing, m.contains_key(k3), m.contains_key(k9)); }
  // CHECK: get 33 -1 contains 1 0

  match(mut m.get_mut(k3)) {
    .some(x) => void(*x = 300);
    .none => void();
  };
  int k1 = 1;
  int gone = match(mut m.remove(k1)) -> int { .some(x) => x; .none => -1; };
  int again = match(mut m.remove(k1)) -> int { .some(x) => x; .none => -1; };
  unsafe { printf("remove %d %d size %zu sum %d\n", gone, again, m.size(), sum_values(m)); }
  // CHECK: remove 10 -1 size 3 sum 390

  // String keys own their strings; lookups borrow one.
  std2::map<std2::string, std2::string> words{};
  mut words.insert(std2::string("pear"), std2::string("green"));
  mut words.insert(std2::string("fig"), std2::string("purple"));
  mut words.insert(std2::string("apple"), std2::string("red"));
  std2::string key("fig");
  int has_fig = words.contains_key(key);
  for (const std2::map_entry<std2::string, std2::string>^ e : words.iter())
    unsafe { printf("word %.*s=%.*s\n", (int)e.key.size(), e.key.data(), (int)e.value.size(), e.value.data()); }
  // CHECK: word apple=red
  // CHECK-NEXT: word fig=purple
  // CHECK-NEXT: word pear=green
  unsafe { printf("fig %d\n", has_fig); }
  // CHECK: fig 1
  return 0;
}
