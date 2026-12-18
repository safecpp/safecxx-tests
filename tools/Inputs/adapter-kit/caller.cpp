// A C++ caller of dot, squares, append_squares and count_distinct, linked from
// the Rust port.
#include <cstdio>
#include "shapes.h"
#feature on safety

int main() {
  Point a { 1, 2 };
  Point b { 3, 4 };
  std::printf("dot from rust %d\n", dot(a, b));
  std::printf("squares from rust %d\n", total(squares(5)));
  std2::vector<int> v {};
  mut v.push_back(100);
  append_squares(4, ^v);
  std::printf("append_squares from rust %d %d\n", total_ref(v), v[4]);
  // The caller's scratch value holds junk, which the port never sees.
  Scratch junk {};
  for (int k = 0; k < 16; ++k) mut junk.slots.push_back(1);
  std::printf("count_distinct from rust %d\n", count_distinct(v.slice(), ^junk));
  return 0;
}
