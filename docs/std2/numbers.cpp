// The examples of spec/std2-guide/numbers.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>
#include <cstdint>
#include <limits>

using namespace std2;
using std::uint8_t;
using std::uint32_t;
using std::uint64_t;


// example: checked_add
void call_checked_add() safe {
  int highest = std::numeric_limits<int>::max();
  assert(checked_add(1, 2) == optional<int>(.some(3)));
  assert(checked_add(highest, 1).is_none());
}

// example: checked_sub
void call_checked_sub() safe {
  assert(checked_sub(5, 7) == optional<int>(.some(-2)));
  assert(checked_sub(5u, 7u).is_none());  // an unsigned number can't be -2
}

// example: checked_mul
void call_checked_mul() safe {
  assert(checked_mul(6, 7) == optional<int>(.some(42)));
  assert(checked_mul(1000000, 1000000).is_none());
}

// example: checked_div
void call_checked_div() safe {
  assert(checked_div(7, 2) == optional<int>(.some(3)));
  assert(checked_div(7, 0).is_none());
}

// example: checked_rem
void call_checked_rem() safe {
  assert(checked_rem(7, 2) == optional<int>(.some(1)));
  assert(checked_rem(7, 0).is_none());
}

// example: checked_neg
void call_checked_neg() safe {
  assert(checked_neg(5) == optional<int>(.some(-5)));
  assert(checked_neg(5u).is_none());
}

// example: wrapping_add
void call_wrapping_add() safe {
  uint8_t a = 250;
  uint8_t b = 10;
  assert(wrapping_add(a, b) == 4);  // 260 - 256
}

// example: wrapping_sub
void call_wrapping_sub() safe {
  uint8_t a = 0;
  uint8_t b = 1;
  assert(wrapping_sub(a, b) == 255);
}

// example: wrapping_mul
void call_wrapping_mul() safe {
  uint8_t a = 100;
  uint8_t b = 3;
  assert(wrapping_mul(a, b) == 44);  // 300 - 256
}

// example: wrapping_neg
void call_wrapping_neg() safe {
  int lowest = std::numeric_limits<int>::min();
  assert(wrapping_neg(5) == -5);
  assert(wrapping_neg(lowest) == lowest);
}

// example: saturating_add
void call_saturating_add() safe {
  uint8_t a = 250;
  uint8_t b = 10;
  assert(saturating_add(a, b) == 255);
}

// example: saturating_sub
void call_saturating_sub() safe {
  assert(saturating_sub(5u, 7u) == 0);
}

// example: saturating_mul
void call_saturating_mul() safe {
  int lowest = std::numeric_limits<int>::min();
  assert(saturating_mul(1000000, -1000000) == lowest);
}

// example: abs
void call_abs() safe {
  assert(std2::abs(-5) == 5);
  assert(std2::abs(-2.5) == 2.5);
}

// example: checked_abs
void call_checked_abs() safe {
  int lowest = std::numeric_limits<int>::min();
  assert(checked_abs(-5) == optional<int>(.some(5)));
  assert(checked_abs(lowest).is_none());
}

// example: unsigned_abs
void call_unsigned_abs() safe {
  int lowest = std::numeric_limits<int>::min();
  assert(unsigned_abs(-5) == 5u);
  assert(unsigned_abs(lowest) == 2147483648u);
}

// example: gcd
void call_gcd() safe {
  assert(gcd(12, 18) == 6u);
  assert(gcd(-12, 18) == 6u);
}

// example: lcm
void call_lcm() safe {
  assert(lcm(4u, 6u) == optional<unsigned>(.some(12)));
  assert(lcm(4000000000u, 3u).is_none());
}

// example: midpoint
void call_midpoint() safe {
  assert(midpoint(0, 5) == 2);  // 2.5, rounded toward 0
  assert(midpoint(5, 0) == 3);  // 2.5, rounded toward 5
  assert(midpoint(1.0, 2.0) == 1.5);
}

// example: popcount
void call_popcount() safe {
  assert(popcount(0b1011u) == 3);
}

// example: countl_zero
void call_countl_zero() safe {
  assert(countl_zero(1u) == 31);
  assert(countl_zero(0u) == 32);
}

// example: countr_zero
void call_countr_zero() safe {
  assert(countr_zero(0b1000u) == 3);
}

// example: rotl
void call_rotl() safe {
  assert(rotl(0x12345678u, 4) == 0x23456781u);
}

// example: rotr
void call_rotr() safe {
  assert(rotr(0x12345678u, 4) == 0x81234567u);
}

// example: has_single_bit
void call_has_single_bit() safe {
  assert(has_single_bit(8u));
  assert(!has_single_bit(6u) && !has_single_bit(0u));
}

// example: bit_floor
void call_bit_floor() safe {
  assert(bit_floor(10u) == 8);
}

// example: bit_ceil
void call_bit_ceil() safe {
  assert(bit_ceil(10u) == optional<unsigned>(.some(16)));
  assert(bit_ceil(3000000000u).is_none());
}

// example: byteswap
void call_byteswap() safe {
  assert(byteswap(0x12345678u) == 0x78563412u);
}

// example: cmp_equal
void call_cmp_equal() safe {
  assert(cmp_equal(5, 5u));
  assert(!cmp_equal(-1, 4294967295u));  // -1 == 4294967295u is true
}

// example: cmp_not_equal
void call_cmp_not_equal() safe {
  assert(cmp_not_equal(-1, 4294967295u));
}

// example: cmp_less
void call_cmp_less() safe {
  assert(cmp_less(-1, 1u));  // -1 < 1u is false
}

// example: cmp_greater
void call_cmp_greater() safe {
  assert(cmp_greater(1u, -1));
}

// example: cmp_less_equal
void call_cmp_less_equal() safe {
  assert(cmp_less_equal(-1, 0u) && cmp_less_equal(0, 0u));
}

// example: cmp_greater_equal
void call_cmp_greater_equal() safe {
  assert(cmp_greater_equal(0u, -1) && cmp_greater_equal(0u, 0));
}

// example: in_range
void call_in_range() safe {
  assert(in_range<uint8_t>(200));
  assert(!in_range<uint8_t>(300) && !in_range<uint8_t>(-1));
}

// example: checked_cast
void call_checked_cast() safe {
  assert(checked_cast<uint8_t>(200).is_some());
  assert(checked_cast<uint8_t>(300).is_none());
}

// example: saturating_cast
void call_saturating_cast() safe {
  assert(saturating_cast<uint8_t>(300) == 255);
  assert(saturating_cast<uint8_t>(-1) == 0);
}

// example: to_bits
void call_to_bits() safe {
  assert(to_bits(1.0f) == 0x3f800000u);
}

// example: from_bits
void call_from_bits() safe {
  assert(from_bits<float>(0x3f800000u) == 1.0f);
}

// example: to_le_bytes
void call_to_le_bytes() safe {
  [unsigned char; 4] bytes = to_le_bytes(0x01020304u);
  assert(bytes[0] == 4 && bytes[3] == 1);
}

// example: to_be_bytes
void call_to_be_bytes() safe {
  [unsigned char; 4] bytes = to_be_bytes(0x01020304u);
  assert(bytes[0] == 1 && bytes[3] == 4);
}

// example: to_ne_bytes
void call_to_ne_bytes() safe {
  [unsigned char; 4] bytes = to_ne_bytes(0x01020304u);
  assert(from_ne_bytes<uint32_t>(bytes) == 0x01020304u);
}

// example: from_le_bytes
void call_from_le_bytes() safe {
  [unsigned char; 4] bytes = {1, 0, 0, 0};
  assert(from_le_bytes<uint32_t>(bytes) == 1);
}

// example: from_be_bytes setup
optional<uint32_t> read_u32(const [unsigned char; dyn]^ buffer) safe {
  if ((*buffer)~length < 4) return .none;
  return to_array<4>(subslice(buffer, 0, 4))
      .map([]([unsigned char; 4] b) safe { return from_be_bytes<uint32_t>(b); });
}

// example: from_be_bytes
void call_from_be_bytes() safe {
  vector<unsigned char> buffer = {0, 0, 1, 2, 99};
  assert(read_u32(buffer.slice()) == optional<uint32_t>(.some(258)));
}

// example: from_ne_bytes
void call_from_ne_bytes() safe {
  [unsigned char; 2] bytes = to_ne_bytes(short(-2));
  assert(from_ne_bytes<short>(bytes) == -2);
}
// end

// example: overflowing_add
void call_overflowing_add() safe {
  uint8_t a = 250;
  uint8_t b = 10;
  (uint8_t, bool) sum = overflowing_add(a, b);
  assert(sum.0 == 4);  // 260 - 256
  assert(sum.1);       // it didn't fit
}

// example: overflowing_sub
void call_overflowing_sub() safe {
  assert(overflowing_sub(5u, 2u) == (3u, false));
  assert(overflowing_sub(0u, 1u).1);
}

// example: overflowing_mul
void call_overflowing_mul() safe {
  assert(overflowing_mul(1000000000u, 10u) == (1410065408u, true));
}

// example: overflowing_neg
void call_overflowing_neg() safe {
  int lowest = std::numeric_limits<int>::min();
  assert(overflowing_neg(5) == (-5, false));
  assert(overflowing_neg(lowest) == (lowest, true));
}

// example: overflowing_abs
void call_overflowing_abs() safe {
  int lowest = std::numeric_limits<int>::min();
  assert(overflowing_abs(-10) == (10, false));
  assert(overflowing_abs(lowest) == (lowest, true));
}

// example: pow
void call_pow() safe {
  assert(std2::pow(2, 10) == 1024);
  assert(std2::pow(-3, 3) == -27);
  assert(std2::pow(7, 0) == 1);
}

// example: checked_pow
void call_checked_pow() safe {
  uint8_t three = 3;
  assert(checked_pow(three, 5).or_panic() == 243);
  assert(checked_pow(three, 6).is_none());  // 729
}

// example: wrapping_pow
void call_wrapping_pow() safe {
  uint8_t three = 3;
  assert(wrapping_pow(three, 6) == 217);  // 729 - 2 * 256
}

// example: saturating_pow
void call_saturating_pow() safe {
  int highest = std::numeric_limits<int>::max();
  int lowest = std::numeric_limits<int>::min();
  assert(saturating_pow(10, 20) == highest);
  assert(saturating_pow(-10, 21) == lowest);
}

// example: overflowing_pow
void call_overflowing_pow() safe {
  uint8_t three = 3;
  (uint8_t, bool) power = overflowing_pow(three, 6);
  assert(power.0 == 217);
  assert(power.1);
}

// example: signum
void call_signum() safe {
  assert(signum(42) == 1);
  assert(signum(0) == 0);
  assert(signum(-42) == -1);
}
// end

int main() {
  call_overflowing_add(); call_overflowing_sub(); call_overflowing_mul(); call_overflowing_neg(); call_overflowing_abs(); call_pow();
  call_checked_pow(); call_wrapping_pow(); call_saturating_pow(); call_overflowing_pow(); call_signum();
  call_checked_add(); call_checked_sub(); call_checked_mul(); call_checked_div();
  call_checked_rem(); call_checked_neg(); call_wrapping_add();
  call_wrapping_sub(); call_wrapping_mul(); call_wrapping_neg();
  call_saturating_add(); call_saturating_sub(); call_saturating_mul();
  call_abs(); call_checked_abs(); call_unsigned_abs(); call_gcd(); call_lcm();
  call_midpoint(); call_popcount(); call_countl_zero(); call_countr_zero();
  call_rotl(); call_rotr(); call_has_single_bit(); call_bit_floor();
  call_bit_ceil(); call_byteswap(); call_cmp_equal(); call_cmp_not_equal();
  call_cmp_less(); call_cmp_greater(); call_cmp_less_equal();
  call_cmp_greater_equal(); call_in_range(); call_checked_cast();
  call_saturating_cast(); call_to_bits(); call_from_bits(); call_to_le_bytes();
  call_to_be_bytes(); call_to_ne_bytes(); call_from_le_bytes();
  call_from_be_bytes(); call_from_ne_bytes();
}
