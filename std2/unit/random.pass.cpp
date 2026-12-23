// std2::random_engine: the ChaCha block function against RFC 8439, the same
// numbers for the same seed, different ones when the system seeds it, ranges
// up to the full width of a type, numbers that are spread evenly, and shuffle
// and choose.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -lm -o %t
// RUN: %t

#include "Inputs/check.h"

#include <cstdint>
#include <limits>

#feature on safety

namespace views = std2::views;

// The test vector of RFC 8439, section 2.3.2.
void rfc8439() safe {
  unsafe {
    std::uint32_t in[16] = {
      0x61707865, 0x3320646e, 0x79622d32, 0x6b206574, 0x03020100, 0x07060504,
      0x0b0a0908, 0x0f0e0d0c, 0x13121110, 0x17161514, 0x1b1a1918, 0x1f1e1d1c,
      0x00000001, 0x09000000, 0x4a000000, 0x00000000};
    const std::uint32_t expected[16] = {
      0xe4e7f110, 0x15593bd1, 0x1fdd0f50, 0xc47120a3, 0xc7f4d1c7, 0x0368c033,
      0x9aaa2204, 0x4e6cd4c3, 0x466482d2, 0x09aa9f07, 0x05d7c214, 0xa2028bd9,
      0xd19c12b5, 0xb94e16de, 0xe883d0cb, 0x4e3c50a2};
    std::uint32_t out[16] = {};
    std2::detail::chacha_block<20>(in, out);
    for (int i = 0; i < 16; ++i) CHECK_EQ(out[i], expected[i]);
  }
}

void seeds() safe {
  std2::random_engine a(42);
  std2::random_engine b(42);
  std2::random_engine c(43);
  int same = 0;
  for (int i : views::iota(0, 100)) {
    std::uint64_t x = mut a.next();
    CHECK_EQ(x, mut b.next());
    if (x == mut c.next()) ++same;
  }
  CHECK_EQ(same, 0);
  // These numbers are part of the interface: a seed gives them everywhere.
  std2::random_engine d(0);
  CHECK_EQ(mut d.next(), 15099616804465966026u);
  CHECK_EQ(mut d.next(), 8354573729380708017u);
  std2::random_engine e{};
  std2::random_engine f{};
  CHECK(mut e.next() != mut f.next());
}

void ranges() safe {
  std2::random_engine rng(3);
  // A die: each side about as often as the others. The seed is fixed, so
  // this always gives the same result.
  std2::vector<int> count{};
  mut count.resize(7, 0);
  for (int i : views::iota(0, 60000)) {
    int side = mut rng.uniform(1, 6);
    CHECK(side >= 1 && side <= 6);
    mut count[static_cast<std::size_t>(side)] += 1;
  }
  for (std::size_t i : views::iota(std::size_t(1), std::size_t(7)))
    CHECK(count[i] > 9600 && count[i] < 10400);

  CHECK_EQ(mut rng.uniform(5, 5), 5);
  CHECK_EQ(mut rng.uniform(-3L, -3L), -3L);
  bool low = false;
  bool high = false;
  for (int i : views::iota(0, 20000)) {
    signed char x = mut rng.uniform(static_cast<signed char>(-128), static_cast<signed char>(127));
    low |= x == -128;
    high |= x == 127;
  }
  CHECK(low && high);
  bool negative = false;
  bool positive = false;
  for (int i : views::iota(0, 100)) {
    std::int64_t x = mut rng.uniform(std::numeric_limits<std::int64_t>::min(),
                                     std::numeric_limits<std::int64_t>::max());
    negative |= x < 0;
    positive |= x > 0;
    // A range for which most draws of 64 bits would be rejected if the
    // limit were computed wrongly.
    std::uint64_t y = mut rng.uniform(std::uint64_t(0), std::uint64_t(1) << 63);
    CHECK(y <= std::uint64_t(1) << 63);
  }
  CHECK(negative && positive);
}

void real_numbers() safe {
  std2::random_engine rng(4);
  double sum = 0;
  for (int i : views::iota(0, 100000)) {
    double x = mut rng.uniform();
    CHECK(x >= 0 && x < 1);
    sum += x;
    float f = mut rng.uniform(1.0f, std::nextafterf(1.0f, 2.0f));
    CHECK(f == 1.0f);
    double y = mut rng.uniform(-5.0, -4.0);
    CHECK(y >= -5 && y < -4);
  }
  CHECK(sum > 49500 && sum < 50500);
  int hits = 0;
  for (int i : views::iota(0, 10000)) {
    if (mut rng.chance(0.25)) ++hits;
    CHECK(!mut rng.chance(0));
    CHECK(mut rng.chance(1));
  }
  CHECK(hits > 2300 && hits < 2700);
}

void slices() safe {
  std2::random_engine rng(5);
  // Each of the six orders of three elements, about equally often.
  std2::vector<int> count{};
  mut count.resize(6, 0);
  for (int i : views::iota(0, 60000)) {
    std2::vector<int> v{0, 1, 2};
    std2::shuffle((mut v).slice(), ^rng);
    CHECK_EQ(v[0] + v[1] + v[2], 3);
    std::size_t order = static_cast<std::size_t>(v[0] * 2 + (v[1] > v[2] ? 1 : 0));
    mut count[order] += 1;
  }
  for (int const^ n : count) CHECK(*n > 9600 && *n < 10400);

  std2::vector<std2::string> words{};
  for (int i : views::iota(0, 50)) mut words.push_back(std2::to_string(i));
  std2::shuffle((mut words).slice(), ^rng);
  CHECK(!std2::is_sorted(words.slice()));
  CHECK_EQ(words.size(), 50u);

  std2::vector<int> v{7, 8};
  mut *std2::choose((mut v).slice(), ^rng).or_panic() = 0;
  CHECK(v[0] == 0 || v[1] == 0);
  std2::vector<int> none{};
  std2::shuffle((mut none).slice(), ^rng);
  CHECK(std2::choose(none.slice(), ^rng).is_none());

  std2::vector<unsigned char> bytes{};
  mut bytes.resize(1001, 0);
  mut rng.fill_bytes((mut bytes).slice());
  int zeros = 0;
  for (unsigned char const^ b : bytes) if (*b == 0) ++zeros;
  CHECK(zeros < 20);
}

int main() safe {
  rfc8439();
  seeds();
  ranges();
  real_numbers();
  slices();
}
