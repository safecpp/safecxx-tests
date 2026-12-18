// A capacity whose byte count doesn't fit in size_t panics before anything
// is allocated. Without the check the multiplication wraps, the allocation
// is tiny and the container writes past it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t resize 2>&1 | FileCheck %s
// RUN: not --crash %t reserve 2>&1 | FileCheck %s
// RUN: not --crash %t string 2>&1 | FileCheck %s
// RUN: not --crash %t huge 2>&1 | FileCheck %s --check-prefix=NOMEM

#feature on safety
#include <std2.h>

int main(int argc, char** argv) safe {
  unsafe { char mode = argc > 1 ? argv[1][2] : ' '; }
  // 2^62 + 1 four-byte elements: the byte count wraps to 4.
  std::size_t wraps = (std::size_t(1) << 62) + 1;
  // CHECK: capacity overflow
  if (mode == 's') {  // resize
    std2::vector<int> v{};
    mut v.resize(wraps, 7);
  } else if (mode == 'r') {  // string
    std2::u32string s{};
    mut s.reserve(wraps);
  } else if (mode == 'g') {  // huge: fits in size_t, but no such memory
    // NOMEM: memory allocation failed
    std2::vector<char> v{};
    mut v.reserve(std::size_t(1) << 62);
  } else {  // reserve
    std2::vector<int> v{};
    mut v.reserve(wraps);
  }
  return 0;
}
