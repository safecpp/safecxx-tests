// std2 numerics: checked, wrapping, saturating and overflowing add / sub /
// mul; pow in each of those forms; signum; gcd; midpoint; and the bit
// operations popcount, countl_zero, countr_zero, rotl, rotr and byteswap.
// Checked at the edges of 8-, 32- and 64-bit types, and for every pair of
// 8-bit values against wider arithmetic.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"
#include <cstdint>

#feature on safety

const int INT_LOW = -2147483647 - 1;
const int INT_HIGH = 2147483647;
const std::int64_t LONG_LOW = -9223372036854775807LL - 1;
const std::int64_t LONG_HIGH = 9223372036854775807LL;
const std::uint64_t ULONG_HIGH = 18446744073709551615ULL;

template<class T>
constexpr bool none(std2::optional<T> v) safe {
  return v.is_none();
}

constexpr void checked() safe {
  CHECK_EQ(std2::checked_add(1, 2).or_panic(), 3);
  CHECK_EQ(std2::checked_add(INT_HIGH, 0).or_panic(), INT_HIGH);
  CHECK(none(std2::checked_add(INT_HIGH, 1)));
  CHECK(none(std2::checked_add(INT_LOW, -1)));
  CHECK_EQ(std2::checked_add(INT_LOW, INT_HIGH).or_panic(), -1);
  CHECK_EQ(std2::checked_sub(5, 7).or_panic(), -2);
  CHECK(none(std2::checked_sub(INT_LOW, 1)));
  CHECK(none(std2::checked_sub(INT_HIGH, -1)));
  CHECK(none(std2::checked_sub(0, INT_LOW)));
  CHECK_EQ(std2::checked_sub(-1, INT_HIGH).or_panic(), INT_LOW);
  CHECK_EQ(std2::checked_mul(6, 7).or_panic(), 42);
  CHECK_EQ(std2::checked_mul(INT_HIGH, 1).or_panic(), INT_HIGH);
  CHECK(none(std2::checked_mul(INT_HIGH, 2)));
  CHECK(none(std2::checked_mul(INT_LOW, -1)));
  CHECK_EQ(std2::checked_mul(INT_LOW, 1).or_panic(), INT_LOW);
  CHECK_EQ(std2::checked_mul(0, INT_LOW).or_panic(), 0);
  // Unsigned: below zero does not fit either.
  CHECK(none(std2::checked_sub(1u, 2u)));
  CHECK(none(std2::checked_add(ULONG_HIGH, std::uint64_t(1))));
  CHECK(none(std2::checked_mul(ULONG_HIGH, std::uint64_t(2))));
  CHECK_EQ(std2::checked_add(LONG_HIGH - 1, std::int64_t(1)).or_panic(), LONG_HIGH);
  CHECK(none(std2::checked_add(LONG_HIGH, std::int64_t(1))));
  CHECK(none(std2::checked_sub(LONG_LOW, std::int64_t(1))));
}

constexpr void wrapping() safe {
  CHECK_EQ(std2::wrapping_add(INT_HIGH, 1), INT_LOW);
  CHECK_EQ(std2::wrapping_sub(INT_LOW, 1), INT_HIGH);
  CHECK_EQ(std2::wrapping_mul(INT_LOW, -1), INT_LOW);
  CHECK_EQ(std2::wrapping_mul(INT_HIGH, 2), -2);
  CHECK_EQ(std2::wrapping_add(1, 2), 3);
  CHECK_EQ(std2::wrapping_add(0u, 4294967295u), 4294967295u);
  CHECK_EQ(std2::wrapping_add(1u, 4294967295u), 0u);
  CHECK_EQ(std2::wrapping_sub(0u, 1u), 4294967295u);
  CHECK_EQ(std2::wrapping_mul(ULONG_HIGH, std::uint64_t(2)), ULONG_HIGH - 1);
  CHECK_EQ(std2::wrapping_add(LONG_HIGH, std::int64_t(1)), LONG_LOW);
}

constexpr void saturating() safe {
  CHECK_EQ(std2::saturating_add(INT_HIGH, 1), INT_HIGH);
  CHECK_EQ(std2::saturating_add(INT_LOW, -1), INT_LOW);
  CHECK_EQ(std2::saturating_add(1, 2), 3);
  CHECK_EQ(std2::saturating_sub(INT_LOW, 1), INT_LOW);
  CHECK_EQ(std2::saturating_sub(INT_HIGH, -1), INT_HIGH);
  CHECK_EQ(std2::saturating_sub(0, INT_LOW), INT_HIGH);
  CHECK_EQ(std2::saturating_sub(5, 7), -2);
  CHECK_EQ(std2::saturating_mul(INT_HIGH, 2), INT_HIGH);
  CHECK_EQ(std2::saturating_mul(INT_HIGH, -2), INT_LOW);
  CHECK_EQ(std2::saturating_mul(INT_LOW, -1), INT_HIGH);
  CHECK_EQ(std2::saturating_mul(INT_LOW, 2), INT_LOW);
  CHECK_EQ(std2::saturating_mul(-3, 4), -12);
  CHECK_EQ(std2::saturating_sub(1u, 2u), 0u);
  CHECK_EQ(std2::saturating_add(4294967295u, 5u), 4294967295u);
  CHECK_EQ(std2::saturating_mul(4294967295u, 2u), 4294967295u);
  CHECK_EQ(std2::saturating_add(LONG_HIGH, std::int64_t(1)), LONG_HIGH);
  CHECK_EQ(std2::saturating_sub(LONG_LOW, std::int64_t(1)), LONG_LOW);
  CHECK_EQ(std2::saturating_add(ULONG_HIGH, std::uint64_t(1)), ULONG_HIGH);
}

// Every pair of 8-bit values, signed and unsigned, against int arithmetic.
void exhaustive_8_bit() safe {
  for (int a = -128; a <= 127; ++a) {
    for (int b = -128; b <= 127; ++b) {
      std::int8_t x = (std::int8_t)a;
      std::int8_t y = (std::int8_t)b;
      int sums[3] { a + b, a - b, a * b };
      std2::optional<std::int8_t> checked[3] {
        std2::checked_add(x, y), std2::checked_sub(x, y), std2::checked_mul(x, y) };
      std::int8_t wrapped[3] {
        std2::wrapping_add(x, y), std2::wrapping_sub(x, y), std2::wrapping_mul(x, y) };
      std::int8_t saturated[3] {
        std2::saturating_add(x, y), std2::saturating_sub(x, y), std2::saturating_mul(x, y) };
      for (int op = 0; op < 3; ++op) {
        int exact = sums[op];
        bool fits = exact >= -128 && exact <= 127;
        CHECK_EQ(checked[op].is_some(), fits);
        CHECK_EQ(wrapped[op], (std::int8_t)(std::uint8_t)(exact & 0xff));
        CHECK_EQ((int)saturated[op], exact < -128 ? -128 : exact > 127 ? 127 : exact);
      }
    }
  }
  for (int a = 0; a <= 255; ++a) {
    for (int b = 0; b <= 255; ++b) {
      std::uint8_t x = (std::uint8_t)a;
      std::uint8_t y = (std::uint8_t)b;
      int sums[3] { a + b, a - b, a * b };
      bool checked[3] {
        std2::checked_add(x, y).is_some(), std2::checked_sub(x, y).is_some(),
        std2::checked_mul(x, y).is_some() };
      std::uint8_t wrapped[3] {
        std2::wrapping_add(x, y), std2::wrapping_sub(x, y), std2::wrapping_mul(x, y) };
      std::uint8_t saturated[3] {
        std2::saturating_add(x, y), std2::saturating_sub(x, y), std2::saturating_mul(x, y) };
      for (int op = 0; op < 3; ++op) {
        int exact = sums[op];
        CHECK_EQ(checked[op], exact >= 0 && exact <= 255);
        CHECK_EQ(wrapped[op], (std::uint8_t)(exact & 0xff));
        CHECK_EQ((int)saturated[op], exact < 0 ? 0 : exact > 255 ? 255 : exact);
      }
    }
  }
}

constexpr void gcd() safe {
  CHECK_EQ(std2::gcd(12, 18), 6u);
  CHECK_EQ(std2::gcd(18, 12), 6u);
  CHECK_EQ(std2::gcd(-12, 18), 6u);
  CHECK_EQ(std2::gcd(12, -18), 6u);
  CHECK_EQ(std2::gcd(-12, -18), 6u);
  CHECK_EQ(std2::gcd(0, 5), 5u);
  CHECK_EQ(std2::gcd(5, 0), 5u);
  CHECK_EQ(std2::gcd(0, 0), 0u);
  CHECK_EQ(std2::gcd(7, 13), 1u);
  CHECK_EQ(std2::gcd(1, INT_HIGH), 1u);
  // The magnitude of the most negative value doesn't fit in int; the
  // unsigned result holds it.
  CHECK_EQ(std2::gcd(INT_LOW, INT_LOW), 2147483648u);
  CHECK_EQ(std2::gcd(INT_LOW, 0), 2147483648u);
  CHECK_EQ(std2::gcd(INT_LOW, 6), 2u);
  CHECK_EQ(std2::gcd(48u, 180u), 12u);
  CHECK_EQ(std2::gcd(ULONG_HIGH, ULONG_HIGH), ULONG_HIGH);
  CHECK_EQ(std2::gcd(LONG_LOW, std::int64_t(0)), std::uint64_t(1) << 63);
}

constexpr void midpoint() safe {
  CHECK_EQ(std2::midpoint(0, 10), 5);
  CHECK_EQ(std2::midpoint(10, 0), 5);
  // Rounded toward the first argument.
  CHECK_EQ(std2::midpoint(0, 5), 2);
  CHECK_EQ(std2::midpoint(5, 0), 3);
  CHECK_EQ(std2::midpoint(-5, 0), -3);
  CHECK_EQ(std2::midpoint(0, -5), -2);
  CHECK_EQ(std2::midpoint(7, 7), 7);
  // Where (a + b) / 2 would overflow.
  CHECK_EQ(std2::midpoint(INT_HIGH, INT_HIGH), INT_HIGH);
  CHECK_EQ(std2::midpoint(INT_HIGH, INT_HIGH - 2), INT_HIGH - 1);
  CHECK_EQ(std2::midpoint(INT_LOW, INT_LOW), INT_LOW);
  CHECK_EQ(std2::midpoint(INT_LOW, INT_HIGH), -1);
  CHECK_EQ(std2::midpoint(INT_HIGH, INT_LOW), 0);
  CHECK_EQ(std2::midpoint(0u, 4294967295u), 2147483647u);
  CHECK_EQ(std2::midpoint(4294967295u, 0u), 2147483648u);
  CHECK_EQ(std2::midpoint(ULONG_HIGH, ULONG_HIGH - 2), ULONG_HIGH - 1);
  CHECK_EQ(std2::midpoint(LONG_LOW, LONG_HIGH), std::int64_t(-1));
  for (int a = -128; a <= 127; ++a) {
    for (int b = -128; b <= 127; ++b) {
      int want = a + (b - a) / 2;
      CHECK_EQ((int)std2::midpoint((std::int8_t)a, (std::int8_t)b), want);
    }
  }
}

constexpr void bits() safe {
  CHECK_EQ(std2::popcount(0u), 0);
  CHECK_EQ(std2::popcount(1u), 1);
  CHECK_EQ(std2::popcount(0xffu), 8);
  CHECK_EQ(std2::popcount(4294967295u), 32);
  CHECK_EQ(std2::popcount(ULONG_HIGH), 64);
  CHECK_EQ(std2::popcount((std::uint8_t)0xa5), 4);

  CHECK_EQ(std2::countl_zero(0u), 32);
  CHECK_EQ(std2::countl_zero(1u), 31);
  CHECK_EQ(std2::countl_zero(0x80000000u), 0);
  CHECK_EQ(std2::countl_zero((std::uint8_t)0), 8);
  CHECK_EQ(std2::countl_zero((std::uint8_t)0x10), 3);
  CHECK_EQ(std2::countl_zero(std::uint64_t(0)), 64);
  CHECK_EQ(std2::countl_zero(std::uint64_t(1)), 63);
  CHECK_EQ(std2::countl_zero(ULONG_HIGH), 0);

  CHECK_EQ(std2::countr_zero(0u), 32);
  CHECK_EQ(std2::countr_zero(1u), 0);
  CHECK_EQ(std2::countr_zero(0x80000000u), 31);
  CHECK_EQ(std2::countr_zero((std::uint8_t)0), 8);
  CHECK_EQ(std2::countr_zero((std::uint8_t)0x10), 4);
  CHECK_EQ(std2::countr_zero(std::uint64_t(0)), 64);
  CHECK_EQ(std2::countr_zero(std::uint64_t(1) << 63), 63);
}

constexpr void rotations() safe {
  CHECK_EQ(std2::rotl(0x80000001u, 1), 0x00000003u);
  CHECK_EQ(std2::rotr(0x80000001u, 1), 0xc0000000u);
  CHECK_EQ(std2::rotl(0x12345678u, 0), 0x12345678u);
  CHECK_EQ(std2::rotl(0x12345678u, 32), 0x12345678u);   // a full turn
  CHECK_EQ(std2::rotl(0x12345678u, 36), 0x23456781u);   // reduced by the width
  CHECK_EQ(std2::rotl(0x12345678u, -4), 0x81234567u);   // negative: the other way
  CHECK_EQ(std2::rotr(0x12345678u, -4), 0x23456781u);
  CHECK_EQ(std2::rotr(0x12345678u, 4), 0x81234567u);
  CHECK_EQ(std2::rotr(0x12345678u, -32), 0x12345678u);
  CHECK_EQ(std2::rotl((std::uint8_t)0x81, 1), (std::uint8_t)0x03);
  CHECK_EQ(std2::rotr((std::uint8_t)0x81, 1), (std::uint8_t)0xc0);
  CHECK_EQ(std2::rotl((std::uint8_t)0x81, 9), (std::uint8_t)0x03);
  CHECK_EQ(std2::rotl((std::uint16_t)0x8001, 4), (std::uint16_t)0x0018);
  CHECK_EQ(std2::rotl(std::uint64_t(1), 63), std::uint64_t(1) << 63);
  CHECK_EQ(std2::rotr(std::uint64_t(1), 1), std::uint64_t(1) << 63);
  // Left then right by the same amount is the identity, for every count.
  for (int count = -70; count <= 70; ++count)
    CHECK_EQ(std2::rotr(std2::rotl(0xdeadbeefu, count), count), 0xdeadbeefu);
}

constexpr void byteswap() safe {
  CHECK_EQ(std2::byteswap(0x12345678u), 0x78563412u);
  CHECK_EQ(std2::byteswap((std::uint16_t)0x1234), (std::uint16_t)0x3412);
  CHECK_EQ(std2::byteswap((std::uint8_t)0x12), (std::uint8_t)0x12);
  CHECK_EQ(std2::byteswap(std::uint64_t(0x0102030405060708ULL)), std::uint64_t(0x0807060504030201ULL));
  CHECK_EQ(std2::byteswap(0u), 0u);
  CHECK_EQ(std2::byteswap(std2::byteswap(0xcafef00du)), 0xcafef00du);
}

constexpr void signed_rotations() safe {
  // A signed value is rotated as its bits.
  CHECK_EQ(std2::rotl(1, 31), INT_LOW);
  CHECK_EQ(std2::rotr(INT_LOW, 31), 1);
  CHECK_EQ(std2::rotl(-1, 7), -1);
  CHECK_EQ(std2::rotl((std::int8_t)0x21, 0), (std::int8_t)0x21);
  CHECK_EQ(std2::rotl((std::int8_t)0x41, 1), (std::int8_t)-126);   // 0x82
  CHECK_EQ(std2::rotr((std::int8_t)1, 1), (std::int8_t)-128);
  CHECK_EQ(std2::rotl((std::int16_t)0, 124), (std::int16_t)0);
  CHECK_EQ(std2::rotl(0x21, 128), 0x21);
  for (int count = -70; count <= 70; ++count)
    CHECK_EQ(std2::rotr(std2::rotl(-559038737, count), count), -559038737);
}

constexpr void overflowing() safe {
  CHECK(std2::overflowing_add(5u, 2u) == (7u, false));
  CHECK(std2::overflowing_add(4294967295u, 1u) == (0u, true));
  CHECK(std2::overflowing_add(INT_HIGH, 1) == (INT_LOW, true));
  CHECK(std2::overflowing_add(INT_LOW, -1) == (INT_HIGH, true));
  CHECK(std2::overflowing_sub(5u, 2u) == (3u, false));
  CHECK(std2::overflowing_sub(0u, 1u) == (4294967295u, true));
  CHECK(std2::overflowing_sub(INT_LOW, 1) == (INT_HIGH, true));
  CHECK(std2::overflowing_mul(5u, 2u) == (10u, false));
  CHECK(std2::overflowing_mul(1000000000u, 10u) == (1410065408u, true));
  CHECK(std2::overflowing_mul(INT_LOW, -1) == (INT_LOW, true));
  CHECK(std2::overflowing_neg(0u) == (0u, false));
  CHECK(std2::overflowing_neg(4294967295u) == (1u, true));
  CHECK(std2::overflowing_neg(5) == (-5, false));
  CHECK(std2::overflowing_neg(INT_LOW) == (INT_LOW, true));
  CHECK(std2::overflowing_abs(10) == (10, false));
  CHECK(std2::overflowing_abs(-10) == (10, false));
  CHECK(std2::overflowing_abs(INT_LOW) == (INT_LOW, true));
  CHECK(std2::overflowing_abs(7u) == (7u, false));
  CHECK(std2::overflowing_add(LONG_HIGH, std::int64_t(1)) == (LONG_LOW, true));
}

constexpr void powers() safe {
  CHECK_EQ(std2::pow((std::uint8_t)3, 5), (std::uint8_t)243);
  CHECK_EQ(std2::pow(2, 30), 1073741824);
  CHECK_EQ(std2::pow(-2, 31), INT_LOW);          // the lowest value fits
  CHECK_EQ(std2::pow(-3, 3), -27);
  CHECK_EQ(std2::pow(0, 0), 1);
  CHECK_EQ(std2::pow(7, 0), 1);
  CHECK_EQ(std2::pow(0, 9), 0);
  CHECK_EQ(std2::pow(1, 4000000000u), 1);
  CHECK_EQ(std2::pow(-1, 4000000001u), -1);
  CHECK_EQ(std2::pow(std::uint64_t(2), 63), std::uint64_t(1) << 63);

  CHECK_EQ(std2::checked_pow((std::uint8_t)3, 5).or_panic(), (std::uint8_t)243);
  CHECK(none(std2::checked_pow((std::uint8_t)3, 6)));
  CHECK(none(std2::checked_pow(2, 31)));
  CHECK_EQ(std2::checked_pow(-2, 31).or_panic(), INT_LOW);
  CHECK(none(std2::checked_pow(-2, 32)));
  CHECK(none(std2::checked_pow(std::uint64_t(2), 64)));
  // A square that overflows but is never a factor of the result.
  CHECK_EQ(std2::checked_pow(46341, 1).or_panic(), 46341);
  CHECK_EQ(std2::checked_pow(65536u, 1).or_panic(), 65536u);
  CHECK(none(std2::checked_pow(65536u, 2)));
  CHECK_EQ(std2::checked_pow(65535u, 2).or_panic(), 4294836225u);

  CHECK_EQ(std2::wrapping_pow((std::uint8_t)3, 6), (std::uint8_t)217);
  CHECK_EQ(std2::wrapping_pow(2u, 32), 0u);
  CHECK_EQ(std2::wrapping_pow(2, 31), INT_LOW);
  CHECK(std2::overflowing_pow((std::uint8_t)3, 6) == ((std::uint8_t)217, true));
  CHECK(std2::overflowing_pow((std::uint8_t)3, 5) == ((std::uint8_t)243, false));
  CHECK(std2::overflowing_pow(2, 31) == (INT_LOW, true));
  CHECK(std2::overflowing_pow(-2, 31) == (INT_LOW, false));

  CHECK_EQ(std2::saturating_pow((std::uint8_t)3, 6), (std::uint8_t)255);
  CHECK_EQ(std2::saturating_pow((std::uint8_t)3, 5), (std::uint8_t)243);
  CHECK_EQ(std2::saturating_pow(10, 20), INT_HIGH);
  CHECK_EQ(std2::saturating_pow(-10, 20), INT_HIGH);
  CHECK_EQ(std2::saturating_pow(-10, 21), INT_LOW);

  // Every 8-bit base and small exponent against repeated multiplication.
  for (int base = -128; base <= 127; ++base) {
    int exact = 1;
    for (unsigned exp = 0; exp <= 9; ++exp) {
      bool fits = exact >= -128 && exact <= 127;
      std2::optional<std::int8_t> got = std2::checked_pow((std::int8_t)base, exp);
      CHECK(got.is_some() == fits);
      if (fits) CHECK_EQ(got.or_panic(), (std::int8_t)exact);
      CHECK_EQ(std2::wrapping_pow((std::int8_t)base, exp), (std::int8_t)exact);
      CHECK_EQ(std2::saturating_pow((std::int8_t)base, exp),
               (std::int8_t)(fits ? exact : exact < 0 ? -128 : 127));
      // Past the range of an 8-bit result the exact value is only tracked
      // while it stays well inside int.
      if (exact > 100000 || exact < -100000) break;
      exact *= base;
    }
  }
}

constexpr void signs() safe {
  CHECK_EQ(std2::signum(10), 1);
  CHECK_EQ(std2::signum(0), 0);
  CHECK_EQ(std2::signum(-42), -1);
  CHECK_EQ(std2::signum(INT_LOW), -1);
  CHECK_EQ(std2::signum(INT_HIGH), 1);
  CHECK_EQ(std2::signum(0u), 0u);
  CHECK_EQ(std2::signum(7u), 1u);
  CHECK_EQ(std2::signum((std::int8_t)-128), (std::int8_t)-1);
  CHECK_EQ(std2::signum(LONG_LOW), std::int64_t(-1));
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(checked);
ALSO_CONSTANT(wrapping);
ALSO_CONSTANT(saturating);
ALSO_CONSTANT(gcd);
ALSO_CONSTANT(midpoint);
ALSO_CONSTANT(bits);
ALSO_CONSTANT(rotations);
ALSO_CONSTANT(byteswap);
ALSO_CONSTANT(signed_rotations);
ALSO_CONSTANT(overflowing);
ALSO_CONSTANT(powers);
ALSO_CONSTANT(signs);

int main() safe {
  checked();
  wrapping();
  saturating();
  exhaustive_8_bit();
  gcd();
  midpoint();
  bits();
  rotations();
  byteswap();
  signed_rotations();
  overflowing();
  powers();
  signs();
  return 0;
}
