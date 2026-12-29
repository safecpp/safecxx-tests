// When memory runs out, the try_ forms report it and leave everything as it
// was, where the plain forms panic: try_new on box, rc and arc; try_reserve
// and try_push_back on vector and deque; try_push_front on deque;
// try_reserve and try_append on string. The nothrow operator new is replaced
// here so that it fails on request, and the program must end normally.
//
// Every string is made before allocations are made to fail, and nothing
// here allocates while they do except the member under test.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#include <cstdlib>
#include <new>

static bool fail_allocations = false;

void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
  return fail_allocations ? nullptr : std::malloc(n);
}

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// The caller's side, handled with a match: 1 if the value went in, 2 if it
// came back and is the text expected.
int pushed_or_back(expected<(), string> r, string_view expected_back) safe {
  return match (r) {
    .ok(_)  => 1;
    .err(s) => s == expected_back ? 2 : 0;
  };
}

int boxed_or_back(expected<box<string>, string> r, string_view text) safe {
  return match (r) {
    .ok(b)  => *b == text ? 1 : 0;
    .err(s) => s == text ? 2 : 0;
  };
}

void smart_pointers() {
  fail_allocations = false;
  assert(boxed_or_back(box<string>::try_new(string("a")), "a") == 1);
  auto r = rc<string>::try_new(string("b"));
  assert(r.is_ok() && *(rel r).or_panic() == "b");
  auto a = arc<string>::try_new(string("c"));
  assert(a.is_ok() && *(rel a).or_panic() == "c");
  // A box made by try_new is an ordinary box.
  box<int> n = box<int>::try_new(5).or_panic();
  *mut n += 1;
  assert((rel n).into_inner() == 6);

  string for_box("a");
  string for_rc("b");
  string for_arc("c");
  fail_allocations = true;
  assert(boxed_or_back(box<string>::try_new(rel for_box), "a") == 2);
  assert(rc<string>::try_new(rel for_rc).err_or_panic() == "b");
  assert(arc<string>::try_new(rel for_arc).err_or_panic() == "c");
  assert(box<int>::try_new(5).err_or_panic() == 5);
  fail_allocations = false;
}

void vectors() {
  string a("a");
  string b("b");
  string c("c");
  string again("c");

  vector<string> v;
  fail_allocations = true;
  assert(!mut v.try_reserve(4));
  assert(mut v.try_reserve(0));  // nothing to allocate
  auto refused = mut v.try_push_back(rel a);
  assert(v.empty() && v.capacity() == 0);
  assert(refused.is_err());
  a = (rel refused).err_or_panic();  // the string is back, and usable

  fail_allocations = false;
  assert(mut v.try_reserve(2) && v.capacity() == 2);
  fail_allocations = true;
  // Within the capacity nothing is allocated, so these can't fail.
  assert(pushed_or_back(mut v.try_push_back(rel a), "") == 1);
  mut v.push_back(rel b);
  // Full, and no memory to grow.
  assert(pushed_or_back(mut v.try_push_back(rel c), "c") == 2);
  assert(!mut v.try_reserve(3));
  assert(v.size() == 2 && v.capacity() == 2 && v[0] == "a" && v[1] == "b");

  fail_allocations = false;
  assert(pushed_or_back(mut v.try_push_back(rel again), "") == 1);
  assert(v.size() == 3 && v.capacity() >= 3 && v[0] == "a" && v[2] == "c");
  // A byte count that doesn't fit in size_t is refused, not wrapped.
  assert(!mut v.try_reserve(std::size_t(-1)));
  assert(!mut v.try_reserve((std::size_t(-1) / sizeof(string)) + 1));
  assert(v.size() == 3 && v[1] == "b");
}

void deques() {
  string a("a");
  string b("b");
  string c("c");
  string d_text("d");
  string under("_");
  string d_again("d");
  string under_again("_");

  deque<string> d;
  fail_allocations = true;
  assert(!mut d.try_reserve(4));
  auto refused = mut d.try_push_back(rel a);
  assert(refused.is_err());
  auto refused_front = mut d.try_push_front((rel refused).err_or_panic());
  assert(refused_front.is_err());
  a = (rel refused_front).err_or_panic();
  assert(d.empty() && d.capacity() == 0);

  fail_allocations = false;
  assert(mut d.try_reserve(3) && d.capacity() == 3);
  fail_allocations = true;
  assert(pushed_or_back(mut d.try_push_back(rel b), "") == 1);
  assert(pushed_or_back(mut d.try_push_front(rel a), "") == 1);  // wraps
  assert(pushed_or_back(mut d.try_push_back(rel c), "") == 1);
  assert(pushed_or_back(mut d.try_push_back(rel d_text), "d") == 2);
  assert(pushed_or_back(mut d.try_push_front(rel under), "_") == 2);
  assert(!mut d.try_reserve(4));
  assert(d.size() == 3 && d[0] == "a" && d[1] == "b" && d[2] == "c");

  fail_allocations = false;
  // Growing a wrapped deque keeps the order.
  assert(pushed_or_back(mut d.try_push_front(rel under_again), "") == 1);
  assert(pushed_or_back(mut d.try_push_back(rel d_again), "") == 1);
  assert(d.size() == 5 && d[0] == "_" && d[1] == "a" && d[4] == "d");
  assert(!mut d.try_reserve(std::size_t(-1)));
  assert(d.size() == 5);
}

void strings() {
  string s;
  fail_allocations = true;
  assert(!mut s.try_reserve(8));
  assert(!mut s.try_append("ab"));
  assert(mut s.try_append(""));  // nothing to add
  assert(s.empty() && s.capacity() == 0);

  fail_allocations = false;
  assert(mut s.try_reserve(4) && s.capacity() == 4);
  fail_allocations = true;
  assert(mut s.try_append("abcd"));    // fits
  assert(!mut s.try_append("e"));      // full
  assert(s == "abcd" && s.capacity() == 4);

  fail_allocations = false;
  assert(mut s.try_append("efgh"));
  assert(s == "abcdefgh" && s.capacity() >= 8);
  assert(!mut s.try_reserve(std::size_t(-1)));
  std2::u32string wide;
  assert(!mut wide.try_reserve((std::size_t(1) << 62) + 1));  // the byte count wraps
  assert(s == "abcdefgh" && wide.empty());
}

int main() {
  smart_pointers();
  vectors();
  deques();
  strings();
}
