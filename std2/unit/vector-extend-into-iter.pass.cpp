// vector::extend and vector::into_iter (Rust's Vec::extend and
// Vec::into_iter), the maps' get_or_insert and panicking operator[] (Rust's
// entry(k).or_insert(v) and map[&k]), and binary_heap. The counted values
// show that a partly used into_iter drops the elements it didn't yield.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

void extend() safe {
  std2::vector<counted> v;
  mut v.push_back(counted(1));
  std2::vector<counted> w;
  mut w.push_back(counted(2));
  mut w.push_back(counted(3));
  mut v.extend((rel w).into_iter());
  CHECK_EQ(v.size(), 3u);
  CHECK_EQ(v[2].value, 3);
  CHECK_EQ(unit::live(), 3);
  CHECK_EQ(unit::copies(), 0);

  // From any iterator of the element type.
  std2::vector<int> a;
  std2::vector<int> b;
  mut b.push_back(4);
  mut b.push_back(5);
  mut a.extend((rel b).into_iter());
  mut a.extend(std2::vector<int>().into_iter());
  CHECK_EQ(a.size(), 2u);
}

void into_iter() safe {
  std2::vector<counted> v;
  for (int i = 0; i < 5; ++i) mut v.push_back(counted(i));
  int sum = 0;
  for (counted c : (rel v).into_iter()) sum += c.value;
  CHECK_EQ(sum, 10);
  CHECK_EQ(unit::live(), 0);

  // Dropping an iterator part way drops the rest.
  std2::vector<counted> w;
  for (int i = 0; i < 5; ++i) mut w.push_back(counted(i));
  {
    auto it = (rel w).into_iter();
    std2::optional<counted> first = mut it.next();
    CHECK(first.is_some());
    CHECK_EQ(unit::live(), 5);
  }
  CHECK_EQ(unit::live(), 0);
}

void map_entries() safe {
  std2::map<int, counted> m;
  *(mut m.get_or_insert(1, counted(10))) = counted(15);
  // The key is present, so the value given is dropped and the stored one
  // kept.
  *(mut m.get_or_insert(1, counted(99))) = counted(16);
  mut m.get_or_insert(0, counted(7));
  CHECK_EQ(m.size(), 2u);
  CHECK_EQ(m[1].value, 16);
  CHECK_EQ(m[0].value, 7);
  CHECK_EQ(unit::live(), 2);

  std2::unordered_map<int, int> u;
  for (int i = 0; i < 100; ++i) *(mut u.get_or_insert(i % 10, 0)) += 1;
  CHECK_EQ(u.size(), 10u);
  for (int i = 0; i < 10; ++i) CHECK_EQ(u[i], 10);
}

void heap() safe {
  std2::binary_heap<int> h;
  mut h.push(3);
  mut h.push(9);
  mut h.push(1);
  CHECK_EQ(*h.top(), 9);
}

int main() safe {
  extend();
  CHECK_EQ(unit::live(), 0);
  into_iter();
  map_entries();
  CHECK_EQ(unit::live(), 0);
  heap();
  return 0;
}
