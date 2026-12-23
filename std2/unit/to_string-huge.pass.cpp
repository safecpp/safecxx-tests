// std2::to_string of a long double gives the value's decimal digits however
// large it is. 1e400 is exact as an x87 long double only to 64 bits, so the
// test checks the length (401 digits) and that every character is a digit,
// not the exact text.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -g %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

bool is(const std2::string^ s, std2::string_view want) safe { return s.str() == want; }

bool all_digits(const std2::string^ s) safe {
  const [char; dyn]^ units = s.str().slice();
  for (std::size_t i = 0; i < (*units)~length; ++i)
    if (units[i] < '0' || units[i] > '9') return false;
  return true;
}

int main() safe {
  // Fits the buffer.
  std2::string small = std2::to_string(1e300L);
  CHECK_EQ(small.size(), 301u);
  CHECK(all_digits(^const small));

  // Does not fit a 400-byte buffer.
  std2::string big = std2::to_string(1e400L);
  CHECK_EQ(big.size(), 401u);
  CHECK(all_digits(^const big));

  // The shortest digits that read back as the same long double.
  CHECK(is(std2::to_string(0.1L), "0.1"));
  CHECK(is(std2::to_string(-2.25L), "-2.25"));
  CHECK(is(std2::to_string(0.0L), "0"));
  CHECK(is(std2::to_string(-0.0L), "-0"));
  CHECK(is(std2::to_string(1200.0L), "1200"));
  CHECK(is(std2::to_string(0.00012L), "0.00012"));
  CHECK(is(std2::to_string(1.0L / 3), "0.33333333333333333334"));

  std2::string huge = std2::to_string(1e4000L);
  // The nearest long double to 1e4000 is just below it, so its exact
  // digits may be 4000 nines-and-more rather than a one and 4000 zeros.
  CHECK(huge.size() == 4000u || huge.size() == 4001u);
  CHECK(all_digits(^const huge));
  return 0;
}
