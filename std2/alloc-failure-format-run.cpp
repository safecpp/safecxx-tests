// try_format and try_to_string return none where format and to_string
// panic: when memory runs out for the text, and for a width taken from an
// argument that is out of range. Both operators new are replaced here so
// that the standard library's allocations and std2's can each be made to
// fail, and the program must end normally.
//
// Nothing here allocates while allocations fail except the function under
// test.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#include <cstdlib>
#include <new>
#include <string>

static bool fail_std = false;   // the standard library's allocations
static bool fail_std2 = false;  // std2's, which don't throw

void* operator new(std::size_t n) {
  if (fail_std) throw std::bad_alloc();
  void* p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
  return fail_std2 ? nullptr : std::malloc(n ? n : 1);
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

#feature on safety
#include <std2.h>
#include <cassert>
#include <climits>
#include <cstdint>
#include <limits>

using namespace std2;

// The caller's side, handled with a match.
std::size_t size_or(optional<string> o, std::size_t otherwise) safe {
  return match (o) {
    .some(text) => text.size();
    .none       => otherwise;
  };
}

void formats() {
  // With memory, the same text as format.
  string name("Ada");
  std::string bytes("a\xff" "b");  // not UTF-8: the lossy path
  vector<int> numbers = {1, 2};
  assert(try_format("{} is {}", name, 36).or_panic() == "Ada is 36");
  assert(try_format("{:>6.2f}|{:<4}|", 3.14159, true).or_panic() == format("{:>6.2f}|{:<4}|", 3.14159, true));
  assert(try_format("{}", bytes).or_panic() == format("{}", bytes));
  assert(try_format("{}", numbers).or_panic() == "[1, 2]");
  assert(size_or(try_format("{:>3000}", 7), 0) == 3000);
  assert(try_format("{:{}}", 7, 3).or_panic() == "  7");

  // A width from an argument that is out of range: format panics.
  assert(try_format("{:{}}", 7, -1).is_none());

  // No memory for the standard library's formatting.
  fail_std = true;
  assert(size_or(try_format("{:>3000}", 7), 99) == 99);
  fail_std = false;

  // No memory for the std2 string that holds the result.
  fail_std2 = true;
  assert(size_or(try_format("{:>3000}", 7), 99) == 99);
  assert(try_format("{}", 7).is_none());
  assert(try_format("{}", bytes).is_none());
  fail_std2 = false;

  // Neither: it works again.
  assert(size_or(try_format("{:>3000}", 7), 0) == 3000);
}

template<class T>
void check_number(T value) {
  string plain = to_string(value);
  assert(try_to_string(value).or_panic() == plain);
  fail_std2 = true;
  bool refused = try_to_string(value).is_none();
  fail_std2 = false;
  assert(refused);
}

void numbers() {
  check_number(0);
  check_number(-1);
  check_number(INT_MIN);
  check_number(std::int64_t(INT64_MIN));
  check_number(std::uint64_t(UINT64_MAX));
  check_number(static_cast<signed char>(-128));
  check_number(1.5);
  check_number(0.1);
  check_number(-1e300);
  check_number(5e-324);
  check_number(1.5f);
  check_number(1.5L);
  check_number(std::numeric_limits<double>::infinity());
  check_number(-std::numeric_limits<double>::infinity());
  check_number(std::numeric_limits<double>::quiet_NaN());
  check_number(true);
  check_number(false);

  assert(try_to_string(42).or_panic() == "42");
  assert(try_to_string(2.5).or_panic() == "2.5");
  assert(try_to_string(true).or_panic() == "true");
}

int main() {
  formats();
  numbers();
}
