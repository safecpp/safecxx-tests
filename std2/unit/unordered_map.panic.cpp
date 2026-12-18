// std2::unordered_map and unordered_set: reserving more buckets than can be
// allocated panics before the table is touched.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t map 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t set 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// OVERFLOW: capacity overflow

#include <cstring>

#feature on safety
#include <std2.h>

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  // A bucket count whose size in bytes doesn't fit in size_t.
  std::size_t huge = ~std::size_t(0) / 2;
  std2::unordered_map<int, int> m{};
  mut m.insert(1, 1);
  unsafe { if (!std::strcmp(mode, "map")) mut m.reserve(huge); }
  std2::unordered_set<int> s{};
  unsafe { if (!std::strcmp(mode, "set")) mut s.reserve(huge); }
  int one = 1;
  return m.contains_key(one) ? 0 : 1;
}
