// Storage for an over-aligned element type is aligned for it: the elements of
// a vector and a deque, and a box's value. box::into_inner frees the box's
// allocation with the deallocation function matching the aligned new.
// UBSan reports a misaligned access and ASan a mismatched delete otherwise.
// See UNSAFE_AUDIT.md, B3.
// XFAIL: *
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cstdint>
#include "../unit/Inputs/check.h"

#feature on safety

struct alignas(4096) page {
  int v;
};

bool aligned(const page^ p) safe {
  unsafe { return reinterpret_cast<std::uintptr_t>(addr *p) % 4096 == 0; }
}

void vector_elements() safe {
  std2::vector<page> v;
  for (int i = 0; i < 9; ++i)
    mut v.push_back(page { i });
  for (int i = 0; i < 9; ++i)
    CHECK(aligned(v[i]));
}

void deque_elements() safe {
  std2::deque<page> d;
  for (int i = 0; i < 9; ++i) {
    mut d.push_back(page { i });
    mut d.push_front(page { -i });
  }
  for (std::size_t i = 0; i < d.size(); ++i)
    CHECK(aligned(d[i]));
}

void box_value() safe {
  std2::box<page> b(page { 7 });
  CHECK(aligned(*b));
  page p = (rel b).into_inner();
  CHECK_EQ(p.v, 7);
}

int main() safe {
  vector_elements();
  deque_elements();
  box_value();
  return 0;
}
