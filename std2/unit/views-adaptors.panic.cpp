// views::stride with a step of zero panics, as do std2::sum and
// std2::product of integers when the result leaves the type's range, in
// either direction.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t stride-zero 2>&1 | FileCheck %s --check-prefix=STRIDE
// RUN: not --crash %t sum 2>&1 | FileCheck %s --check-prefix=SUM
// RUN: not --crash %t sum-negative 2>&1 | FileCheck %s --check-prefix=SUM
// RUN: not --crash %t sum-unsigned 2>&1 | FileCheck %s --check-prefix=SUM
// RUN: not --crash %t product 2>&1 | FileCheck %s --check-prefix=PRODUCT
// RUN: not --crash %t product-negative 2>&1 | FileCheck %s --check-prefix=PRODUCT
// RUN: %t none
// STRIDE: views::stride with a step of zero
// SUM: sum overflowed
// PRODUCT: product overflowed

#include <cstring>

#feature on safety
#include <std2.h>

namespace views = std2::views;

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  std2::vector<int> big{};
  mut big.push_back(0x7fffffff);
  mut big.push_back(1);
  std2::vector<int> small{};
  mut small.push_back(-0x7fffffff - 1);
  mut small.push_back(-1);
  std2::vector<unsigned> u{};
  mut u.push_back(0xffffffffu);
  mut u.push_back(1u);
  std2::vector<int> wide{};
  mut wide.push_back(65536);
  mut wide.push_back(65536);
  std2::vector<int> mixed{};
  mut mixed.push_back(-65536);
  mut mixed.push_back(65536);
  long long r = 0;
  unsafe {
    if (!std::strcmp(mode, "stride-zero")) r = std2::count(views::stride(big.iter(), 0));
    if (!std::strcmp(mode, "sum")) r = std2::sum(big.iter());
    if (!std::strcmp(mode, "sum-negative")) r = std2::sum(small.iter());
    if (!std::strcmp(mode, "sum-unsigned")) r = std2::sum(u.iter());
    if (!std::strcmp(mode, "product")) r = std2::product(wide.iter());
    if (!std::strcmp(mode, "product-negative")) r = std2::product(mixed.iter());
  }
  return r == 0 ? 0 : 1;
}
