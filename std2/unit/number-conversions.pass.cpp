// Conversions between numbers: cmp_less and the other comparisons, in_range,
// checked_cast and saturating_cast, for every pair of 8-bit values against
// wider arithmetic and at the edges of 64-bit types; to_bits and from_bits;
// to_le_bytes, to_be_bytes, to_ne_bytes and their opposites.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"
#include <cstdint>

#feature on safety

using std::int64_t;
using std::uint64_t;
using s8 = signed char;
using u8 = unsigned char;

const int64_t LONG_LOW = -9223372036854775807LL - 1;
const int64_t LONG_HIGH = 9223372036854775807LL;
const uint64_t ULONG_HIGH = 18446744073709551615ULL;

template<class T, class U>
constexpr void compare(T a, U b, int x, int y) safe {
  CHECK_EQ(std2::cmp_equal(a, b), x == y);
  CHECK_EQ(std2::cmp_not_equal(a, b), x != y);
  CHECK_EQ(std2::cmp_less(a, b), x < y);
  CHECK_EQ(std2::cmp_greater(a, b), x > y);
  CHECK_EQ(std2::cmp_less_equal(a, b), x <= y);
  CHECK_EQ(std2::cmp_greater_equal(a, b), x >= y);
}

void every_8_bit_pair() safe {
  for (int i = -128; i < 256; ++i)
    for (int j = -128; j < 256; ++j) {
      if (i < 128 && j < 128) compare(static_cast<s8>(i), static_cast<s8>(j), i, j);
      if (i < 128 && j >= 0) compare(static_cast<s8>(i), static_cast<u8>(j), i, j);
      if (i >= 0 && j < 128) compare(static_cast<u8>(i), static_cast<s8>(j), i, j);
      if (i >= 0 && j >= 0) compare(static_cast<u8>(i), static_cast<u8>(j), i, j);
    }
}

constexpr void narrow() safe {
  for (int i = -1000; i <= 1000; ++i) {
    bool fits_signed = i >= -128 && i <= 127;
    bool fits_unsigned = i >= 0 && i <= 255;
    CHECK_EQ(std2::in_range<s8>(i), fits_signed);
    CHECK_EQ(std2::in_range<u8>(i), fits_unsigned);
    CHECK_EQ(std2::checked_cast<s8>(i).is_some(), fits_signed);
    CHECK_EQ(std2::checked_cast<u8>(i).is_some(), fits_unsigned);
    if (fits_signed) CHECK_EQ(int(std2::checked_cast<s8>(i).or_panic()), i);
    if (fits_unsigned) CHECK_EQ(int(std2::checked_cast<u8>(i).or_panic()), i);
    CHECK_EQ(int(std2::saturating_cast<s8>(i)), i < -128 ? -128 : i > 127 ? 127 : i);
    CHECK_EQ(int(std2::saturating_cast<u8>(i)), i < 0 ? 0 : i > 255 ? 255 : i);
  }
}

constexpr void edges() safe {
  CHECK(std2::cmp_less(-1, 1u));
  CHECK(std2::cmp_less(LONG_LOW, uint64_t(0)));
  CHECK(std2::cmp_less(LONG_HIGH, ULONG_HIGH));
  CHECK(!std2::cmp_equal(int64_t(-1), ULONG_HIGH));
  CHECK(std2::in_range<int64_t>(uint64_t(LONG_HIGH)));
  CHECK(!std2::in_range<int64_t>(uint64_t(LONG_HIGH) + 1));
  CHECK(!std2::in_range<uint64_t>(-1));
  CHECK(std2::checked_cast<uint64_t>(LONG_LOW).is_none());
  CHECK_EQ(std2::checked_cast<uint64_t>(LONG_HIGH).or_panic(), uint64_t(LONG_HIGH));
  CHECK_EQ(std2::saturating_cast<int64_t>(ULONG_HIGH), LONG_HIGH);
  CHECK_EQ(std2::saturating_cast<uint64_t>(LONG_LOW), uint64_t(0));
  CHECK_EQ(std2::saturating_cast<int>(LONG_LOW), -2147483647 - 1);
}

constexpr void bits() safe {
  CHECK_EQ(std2::to_bits(1.0f), 0x3f800000u);
  CHECK_EQ(std2::to_bits(-0.0), 0x8000000000000000ull);
  CHECK_EQ(std2::from_bits<float>(0x40490fdbu), 3.14159274f);
  CHECK_EQ(std2::from_bits<double>(0x4000000000000000ull), 2.0);
  // A NaN keeps its payload.
  double nan = std2::from_bits<double>(0x7ff8000000001234ull);
  CHECK(nan != nan);
  CHECK_EQ(std2::to_bits(nan), 0x7ff8000000001234ull);
}

template<class T>
constexpr void round_trip(T x) safe {
  CHECK_EQ(std2::from_le_bytes<T>(std2::to_le_bytes(x)), x);
  CHECK_EQ(std2::from_be_bytes<T>(std2::to_be_bytes(x)), x);
  CHECK_EQ(std2::from_ne_bytes<T>(std2::to_ne_bytes(x)), x);
}

void bytes() safe {
  [unsigned char; 4] le = std2::to_le_bytes(0x01020384u);
  CHECK(le[0] == 0x84 && le[1] == 3 && le[2] == 2 && le[3] == 1);
  [unsigned char; 4] be = std2::to_be_bytes(0x01020384u);
  CHECK(be[0] == 1 && be[1] == 2 && be[2] == 3 && be[3] == 0x84);
  // The machine's order: what the object representation holds.
  unsigned x = 0x01020384u;
  [unsigned char; 4] ne = std2::to_ne_bytes(x);
  unsafe { bool same = memcmp(&x, (*^const ne)~as_pointer, 4) == 0; }
  CHECK(same);

  round_trip(static_cast<s8>(-128));
  round_trip(static_cast<u8>(255));
  round_trip('x');
  round_trip(static_cast<short>(-2));
  round_trip(static_cast<unsigned short>(0xfffe));
  round_trip(-2147483647 - 1);
  round_trip(LONG_LOW);
  round_trip(int64_t(-1));
  round_trip(ULONG_HIGH - 1);

  // Reading a number from a buffer.
  std2::vector<unsigned char> buffer { 9, 0, 0, 1, 2, 9 };
  auto field = std2::to_array<4>(std2::subslice(buffer.slice(), 1, 5));
  CHECK_EQ(std2::from_be_bytes<int>((rel field).or_panic()), 258);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(narrow);
ALSO_CONSTANT(edges);
ALSO_CONSTANT(bits);

int main() safe {
  every_8_bit_pair();
  narrow();
  edges();
  bits();
  bytes();
  return 0;
}
