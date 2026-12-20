// Iterating containers whose elements hold a lifetime: a vector of shared
// borrows, of mutable borrows and of string_views, through a shared and a
// mutable borrow of the vector and through the slice_iterator iter() gives.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

int sum(const std2::vector<const int^>^ v) safe {
  int s = 0;
  for (const int^ const^ x : *v)
    s += **x;
  return s;
}

int main() safe {
  int a = 1;
  int b = 2;
  {
    std2::vector<const int^> v {};
    mut v.push_back(^const a);
    mut v.push_back(^const b);
    CHECK(sum(^const v) == 3);
    int s = 0;
    for (const int^ const^ x : v.iter())
      s += **x;
    CHECK(s == 3);
  }
  {
    std2::vector<int^> v {};
    mut v.push_back(^a);
    mut v.push_back(^b);
    for (int^ ^x : ^v)
      **x += 10;
  }
  CHECK(a == 11);
  CHECK(b == 12);

  std2::string s1("ab");
  std2::string s2("cde");
  std2::vector<std2::string_view> views {};
  mut views.push_back(s1.str());
  mut views.push_back(s2.str());
  std::size_t n = 0;
  for (const std2::string_view^ x : views)
    n += x->size();
  CHECK(n == 5);
  return 0;
}
