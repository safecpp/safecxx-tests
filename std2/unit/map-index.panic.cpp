// The maps' operator[] panics for a key the map doesn't contain, as Rust's
// map[&key] does.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t present
// RUN: not --crash %t map 2>&1 | FileCheck %s --check-prefix=MAP
// RUN: not --crash %t unordered 2>&1 | FileCheck %s --check-prefix=UNORDERED
// MAP: std2::map: key not found
// UNORDERED: std2::unordered_map: key not found

#include <cstring>

#feature on safety
#include <std2.h>

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  std2::map<int, int> m;
  mut m.insert(1, 2);
  std2::unordered_map<int, int> u;
  mut u.insert(1, 2);
  int v = m[1] + u[1];
  unsafe { if (!std::strcmp(mode, "map")) v = m[3]; }
  unsafe { if (!std::strcmp(mode, "unordered")) v = u[3]; }
  return v == 4 ? 0 : 1;
}
