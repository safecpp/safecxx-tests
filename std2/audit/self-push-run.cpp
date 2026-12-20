// Pushing a copy of a vector's own element across many reallocations: the
// copy is made before the call, so growth never reads an element it has
// already moved. Heap-allocated strings make a stale read visible to ASan.
// See UNSAFE_AUDIT.md, site 23.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void strings() safe {
  std2::vector<std2::string> v;
  mut v.push_back(std2::string("an element long enough to live on the heap"));
  for (int i = 0; i < 100; ++i) {
    std2::string s = cpy v[v.size() - 1];
    mut v.push_back(rel s);
  }
  CHECK_EQ(v.size(), 101u);
  for (std::size_t i = 0; i < v.size(); ++i)
    CHECK(v[i] == std2::string_view("an element long enough to live on the heap"));
}

void counted() safe {
  {
    std2::vector<unit::counted> v;
    mut v.push_back(unit::counted(5));
    for (int i = 0; i < 100; ++i) {
      unit::counted c = cpy v[0];
      mut v.push_back(rel c);
    }
    CHECK_EQ(unit::live(), 101);
    for (std::size_t i = 0; i < v.size(); ++i)
      CHECK_EQ(v[i].value, 5);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  strings();
  counted();
  return 0;
}
