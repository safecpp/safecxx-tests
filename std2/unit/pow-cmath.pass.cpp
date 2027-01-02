// pow without 'std2::', after 'using namespace std2' in a file that includes
// <cmath>, is std2's power of an integer and not the floating-point pow of
// <cmath>. libc++ declares a pow of any two arithmetic types at global scope,
// which is an exact match for pow(2, 10); std2's overload for an int exponent
// is more specialized and wins. Exponents of other integer types are taken
// with 'std2::', and a negative one panics.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -lm -o %t
// RUN: %t
// RUN: not --crash %t negative 2>&1 | FileCheck %s --check-prefix=NEGATIVE
// RUN: not --crash %t negative-long 2>&1 | FileCheck %s --check-prefix=NEGATIVE
// RUN: not --crash %t large 2>&1 | FileCheck %s --check-prefix=LARGE
// NEGATIVE: pow: the exponent is negative
// LARGE: pow: the result doesn't fit in the type

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>

#feature on safety
#include <std2.h>

using namespace std2;

static_assert(std::is_same_v<decltype(pow(2, 10)), int>);
static_assert(std::is_same_v<decltype(pow(2u, 10)), unsigned>);
static_assert(std::is_same_v<decltype(pow(2, 10u)), int>);
static_assert(std::is_same_v<decltype(pow(std::int64_t(2), 10)), std::int64_t>);
static_assert(std::is_same_v<decltype(pow(std::uint8_t(2), 3)), std::uint8_t>);
static_assert(pow(2, 10) == 1024);
static_assert(pow(-3, 3) == -27);
static_assert(pow(2, 10u) == 1024);

// The floating-point one is still there for floating-point arguments.
static_assert(std::is_same_v<decltype(pow(2.0, 10.0)), double>);

// Exponents of the other integer types.
static_assert(std::is_same_v<decltype(std2::pow(2, std::int64_t(10))), int>);
static_assert(std2::pow(2, std::int64_t(10)) == 1024);
static_assert(std2::pow(2, std::uint64_t(10)) == 1024);
static_assert(std2::pow(std::int64_t(3), std::uint8_t(4)) == 81);
static_assert(std2::pow(2, short(5)) == 32);
// Above the range of unsigned: the bases -1, 0 and 1 have a result.
static_assert(std2::pow(1, std::uint64_t(1) << 40) == 1);
static_assert(std2::pow(0, std::uint64_t(1) << 40) == 0);
static_assert(std2::pow(-1, std::uint64_t(1) << 40) == 1);
static_assert(std2::pow(-1, (std::uint64_t(1) << 40) + 1) == -1);
static_assert(std2::pow(-1, (std::int64_t(1) << 40) + 1) == -1);

int main(int argc, char** argv) {
  if (argc > 1 && !std::strcmp(argv[1], "negative")) {
    int exp = -1;
    return pow(2, exp);
  }
  if (argc > 1 && !std::strcmp(argv[1], "negative-long")) {
    std::int64_t exp = -1;
    return std2::pow(2, exp);
  }
  if (argc > 1 && !std::strcmp(argv[1], "large")) {
    std::uint64_t exp = std::uint64_t(1) << 40;
    return std2::pow(2, exp);
  }
  int ten = 10;
  assert(pow(2, ten) == 1024);
  assert(pow(-3, 3) == -27);
  assert(pow(2.0, 0.5) > 1.41 && pow(2.0, 0.5) < 1.42);
}
