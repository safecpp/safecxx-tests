// A library header with no Safe C++ annotations. mylib.apinotes marks some of
// its functions safe.
#pragma once

namespace mylib {
int checked(int x);
int legacy(int x);

struct Widget {
  int n;
  int size() const { return n; }
};
} // namespace mylib
