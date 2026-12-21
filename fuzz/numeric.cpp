// Differential fuzz driver: std2's integer functions against the same
// arithmetic done in 128 bits, where nothing overflows, and against the
// <bit> and <numeric> functions of std. Each input is tried at 8, 16, 32
// and 64 bits, signed and unsigned.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 3000 | FileCheck %s
// CHECK: fuzz ok: 3000 inputs

#include "Inputs/fuzz.h"
#include <bit>
#include <limits>
#include <numeric>
#include <type_traits>

#feature on safety
#include <std2.h>

using wide = __int128;

// A value of T made from eight input bytes, with the extremes and the
// values next to zero made likely.
template<class T>
static T pick(FuzzInput& in) {
  unsigned kind = mut in.byte() % 8;
  if (kind == 0) return std::numeric_limits<T>::max();
  if (kind == 1) return std::numeric_limits<T>::min();
  if (kind == 2) return T(0);
  if (kind == 3) return T(1);
  if (kind == 4) return static_cast<T>(-1);
  std::uint64_t bits = 0;
  for (int i = 0; i < 8; ++i) bits = (bits << 8) | mut in.byte();
  if (kind == 5) bits &= 0xff;
  return static_cast<T>(bits);
}

template<class T>
static void arithmetic(FuzzInput& in) {
  T a = pick<T>(mut in);
  T b = pick<T>(mut in);
  wide lo = std::numeric_limits<T>::min();
  wide hi = std::numeric_limits<T>::max();
  // Sums and differences of 64-bit values fit in 128 signed bits.
  wide results[2] = { wide(a) + wide(b), wide(a) - wide(b) };
  std2::optional<T> checked[2] = { std2::checked_add(a, b), std2::checked_sub(a, b) };
  T wrapped[2] = { std2::wrapping_add(a, b), std2::wrapping_sub(a, b) };
  T saturated[2] = { std2::saturating_add(a, b), std2::saturating_sub(a, b) };
  for (int i = 0; i < 2; ++i) {
    wide r = results[i];
    bool fits = r >= lo && r <= hi;
    FUZZ_CHECK(checked[i].is_some() == fits);
    if (fits) FUZZ_CHECK(wide(checked[i].or_panic()) == r);
    // Wrapping keeps the low bits of the exact result.
    FUZZ_CHECK(wrapped[i] == static_cast<T>(static_cast<std::make_unsigned_t<T>>(static_cast<unsigned __int128>(r))));
    FUZZ_CHECK(wide(saturated[i]) == (r < lo ? lo : r > hi ? hi : r));
  }

  // A product of unsigned 64-bit values needs all 128 bits unsigned; a
  // signed product fits in 128 signed bits.
  std2::optional<T> product = std2::checked_mul(a, b);
  if (std::is_unsigned_v<T>) {
    unsigned __int128 r = static_cast<unsigned __int128>(a) * static_cast<unsigned __int128>(b);
    bool fits = r <= static_cast<unsigned __int128>(hi);
    FUZZ_CHECK(product.is_some() == fits);
    if (fits) FUZZ_CHECK(static_cast<unsigned __int128>(product.or_panic()) == r);
    FUZZ_CHECK(std2::wrapping_mul(a, b) == static_cast<T>(r));
    FUZZ_CHECK(std2::saturating_mul(a, b) == (fits ? static_cast<T>(r) : std::numeric_limits<T>::max()));
  } else {
    wide r = wide(a) * wide(b);
    bool fits = r >= lo && r <= hi;
    FUZZ_CHECK(product.is_some() == fits);
    if (fits) FUZZ_CHECK(wide(product.or_panic()) == r);
    FUZZ_CHECK(std2::wrapping_mul(a, b) == static_cast<T>(static_cast<std::make_unsigned_t<T>>(static_cast<unsigned __int128>(r))));
    FUZZ_CHECK(wide(std2::saturating_mul(a, b)) == (r < lo ? lo : r > hi ? hi : r));
  }

  // gcd of the magnitudes, which always fits the unsigned type.
  unsigned __int128 ma = a < 0 ? static_cast<unsigned __int128>(-wide(a)) : static_cast<unsigned __int128>(a);
  unsigned __int128 mb = b < 0 ? static_cast<unsigned __int128>(-wide(b)) : static_cast<unsigned __int128>(b);
  while (mb != 0) {
    unsigned __int128 t = ma % mb;
    ma = mb;
    mb = t;
  }
  FUZZ_CHECK(static_cast<unsigned __int128>(std2::gcd(a, b)) == ma);

  // The midpoint, rounded toward the first argument: half the distance,
  // rounded toward zero, away from a.
  wide mid = wide(a) + (wide(b) - wide(a)) / 2;
  FUZZ_CHECK(wide(std2::midpoint(a, b)) == mid);
  FUZZ_CHECK(std2::midpoint(a, b) == std::midpoint(a, b));
}

template<class T>
static void bits(FuzzInput& in) {
  T x = pick<T>(mut in);
  int count = static_cast<int>(mut in.byte()) - 128;
  FUZZ_CHECK(std2::popcount(x) == std::popcount(x));
  FUZZ_CHECK(std2::countl_zero(x) == std::countl_zero(x));
  FUZZ_CHECK(std2::countr_zero(x) == std::countr_zero(x));
  FUZZ_CHECK(std2::rotl(x, count) == std::rotl(x, count));
  FUZZ_CHECK(std2::rotr(x, count) == std::rotr(x, count));
  FUZZ_CHECK(std2::byteswap(std2::byteswap(x)) == x);
  T swapped = std2::byteswap(x);
  for (std::size_t i = 0; i < sizeof(T); ++i)
    FUZZ_CHECK(((x >> (8 * i)) & 0xff) == ((swapped >> (8 * (sizeof(T) - 1 - i))) & 0xff));
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  while (!in.done()) {
    switch (mut in.byte() % 12) {
    case 0: arithmetic<signed char>(mut in); break;
    case 1: arithmetic<unsigned char>(mut in); break;
    case 2: arithmetic<short>(mut in); break;
    case 3: arithmetic<unsigned short>(mut in); break;
    case 4: arithmetic<int>(mut in); break;
    case 5: arithmetic<unsigned>(mut in); break;
    case 6: arithmetic<long long>(mut in); break;
    case 7: arithmetic<unsigned long long>(mut in); break;
    case 8: bits<unsigned char>(mut in); break;
    case 9: bits<unsigned short>(mut in); break;
    case 10: bits<unsigned>(mut in); break;
    default: bits<unsigned long long>(mut in); break;
    }
  }
  return 0;
}
