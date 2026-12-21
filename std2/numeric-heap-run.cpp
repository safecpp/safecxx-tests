// std2 numerics (checked, wrapping and saturating arithmetic, gcd,
// midpoint, bit operations) and the stack and priority_queue adaptors.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s

#feature on safety
#include <std2.h>
#include <climits>

long long got(std2::optional<int> v) safe {
  return match(v) -> long long { .some(x) => x; .none => -999999999999LL; };
}

struct Job {
  int priority;
  std2::string name;
};

int main() safe {
  unsafe { printf("checked %lld %lld %lld %lld %lld %lld\n", got(std2::checked_add(1, 2)), got(std2::checked_add(INT_MAX, 1)),
                  got(std2::checked_sub(INT_MIN, 1)), got(std2::checked_sub(5, 7)), got(std2::checked_mul(1 << 20, 1 << 12)), got(std2::checked_mul(-4, 5))); }
  // CHECK: checked 3 -999999999999 -999999999999 -2 -999999999999 -20
  unsafe { printf("checked unsigned %d %d\n", std2::checked_sub(1u, 2u).is_none(), std2::checked_add((unsigned char)200, (unsigned char)100).is_none()); }
  // CHECK: checked unsigned 1 1
  unsafe { printf("wrapping %d %d %u %d %d\n", std2::wrapping_add(INT_MAX, 1) == INT_MIN, std2::wrapping_sub(INT_MIN, 1) == INT_MAX,
                  std2::wrapping_sub(1u, 2u), (int)std2::wrapping_mul((unsigned short)65535, (unsigned short)65535), (int)std2::wrapping_add((signed char)127, (signed char)1)); }
  // CHECK: wrapping 1 1 4294967295 1 -128
  unsafe { printf("saturating %d %d %d %d %u %u %d\n", std2::saturating_add(INT_MAX, 5) == INT_MAX, std2::saturating_add(INT_MIN, -5) == INT_MIN,
                  std2::saturating_sub(INT_MIN, 5) == INT_MIN, std2::saturating_sub(INT_MAX, -5) == INT_MAX,
                  std2::saturating_sub(3u, 5u), std2::saturating_mul(1u << 20, 1u << 20), std2::saturating_mul(INT_MAX, -2) == INT_MIN); }
  // CHECK: saturating 1 1 1 1 0 4294967295 1
  unsafe { printf("gcd %u %u %u %u %u\n", std2::gcd(12, 18), std2::gcd(-12, 18), std2::gcd(0, 0), std2::gcd(0, -7), std2::gcd(INT_MIN, INT_MIN)); }
  // CHECK: gcd 6 6 0 7 2147483648
  unsafe { printf("midpoint %d %d %d %d %u %d\n", std2::midpoint(1, 4), std2::midpoint(4, 1), std2::midpoint(INT_MIN, INT_MAX), std2::midpoint(INT_MAX, INT_MIN),
                  std2::midpoint(0u, UINT_MAX), (int)std2::midpoint((short)-32768, (short)32767)); }
  // CHECK: midpoint 2 3 -1 0 2147483647 -1
  unsafe { printf("bits %d %d %d %d %d %d\n", std2::popcount(0xf0f0u), std2::popcount(0u), std2::countl_zero(1u), std2::countl_zero(0u),
                  std2::countr_zero(8u), std2::countr_zero((unsigned char)0)); }
  // CHECK: bits 8 0 31 32 3 8
  unsafe { printf("rotate %x %x %x %x %x\n", std2::rotl(0x80000001u, 1), std2::rotr(0x80000001u, 1), std2::rotl(0x12345678u, 32), std2::rotl(0x12345678u, -4),
                  (unsigned)std2::rotl((unsigned char)0x81, 9)); }
  // CHECK: rotate 3 c0000000 12345678 81234567 3
  unsafe { printf("byteswap %x %x %llx\n", std2::byteswap(0x12345678u), (unsigned)std2::byteswap((unsigned short)0xabcd), (unsigned long long)std2::byteswap(0x0102030405060708ull)); }
  // CHECK: byteswap 78563412 cdab 807060504030201

  std2::stack<std2::string> s{};
  mut s.push(std2::string("a"));
  mut s.push(std2::string("b"));
  mut s.top().append("!");
  std2::stack<std2::string> copy = cpy s;
  std2::string top = mut s.pop().or_panic();
  unsafe { printf("stack %.*s %zu %.*s %zu\n", (int)top.size(), top.data(), s.size(), (int)s.top().size(), s.top().data(), copy.size()); }
  // CHECK: stack b! 1 a 2
  mut s.pop();
  unsafe { printf("stack empty %d %d\n", s.empty(), mut s.pop().is_none()); }
  // CHECK: stack empty 1 1

  std2::priority_queue<int> q{};
  int values[10] = {5, 1, 9, 3, 9, 7, 2, 8, 6, 4};
  for (int v : values) mut q.push(v);
  unsafe { printf("heap %zu %d:", q.size(), *q.top()); }
  for (;;) {
    auto v = mut q.pop();
    if (v.is_none()) break;
    unsafe { printf(" %d", (rel v).or_panic()); }
  }
  unsafe { printf("\n"); }
  // CHECK: heap 10 9: 9 9 8 7 6 5 4 3 2 1

  // With a comparison: the smallest priority number first.
  auto later = [](const Job^ a, const Job^ b) safe { return b->priority < a->priority; };
  std2::priority_queue<Job, decltype(later)> jobs(later);
  mut jobs.push(Job{3, std2::string("three")});
  mut jobs.push(Job{1, std2::string("one")});
  mut jobs.push(Job{2, std2::string("two")});
  for (;;) {
    auto j = mut jobs.pop();
    if (j.is_none()) break;
    Job job = (rel j).or_panic();
    unsafe { printf("job %d %.*s\n", job.priority, (int)job.name.size(), job.name.data()); }
  }
  // CHECK: job 1 one
  // CHECK-NEXT: job 2 two
  // CHECK-NEXT: job 3 three
  mut jobs.push(Job{9, std2::string("left in the queue")});
  return 0;
}
