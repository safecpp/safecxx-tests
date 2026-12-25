// Values at the edges: numbers too large or too small to parse, the shortest
// digits of large ones, NaN in the order of vectors and pairs, times whose
// offset brings them into range, a comparison with state in a priority_queue,
// atomics that wrap, and a file older than the epoch.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsafecxx-overflow-panic -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: touch -d 1905-01-01T00:00:00.25Z %t.old
// RUN: %t %t.old

#include "Inputs/check.h"
#include <cfloat>
#include <climits>
#include <cstring>
#include <std2/filesystem.h>

#feature on safety

using std2::parse;
using std2::parse_error;
using std2::vector;

bool is(std2::string s, std2::string_view want) safe { return s.str() == want; }

void parsing() safe {
  double inf = std2::parse<double>("inf").or_panic();
  CHECK(parse<double>("1e999").or_panic() == inf);
  CHECK(parse<double>("-1e999").or_panic() == -inf);
  CHECK(parse<double>("1e-999").or_panic() == 0);
  CHECK(parse<double>("1e99999999999999999999999").or_panic() == inf);
  CHECK(parse<double>("0.000001e-99999999999999999999999").or_panic() == 0);
  CHECK(parse<double>("0.0001e400").or_panic() == inf);
  CHECK(parse<double>("1000000e-400").or_panic() == 0);
  CHECK(parse<float>("1e39").or_panic() == static_cast<float>(inf));
  CHECK(parse<float>("1e-60").or_panic() == 0);
  CHECK(parse<double>("1e999abc").err_or_panic() == parse_error::invalid);
  CHECK(parse<double>("1e-999 x").err_or_panic() == parse_error::invalid);
  CHECK(parse<int>("99999999999").err_or_panic() == parse_error::overflow);
  CHECK(parse<int>("99999999999abc").err_or_panic() == parse_error::invalid);
  CHECK(parse<int>("99999999999abc", 10).err_or_panic() == parse_error::invalid);
}

void printing() safe {
  CHECK(is(std2::to_string(1e23), "100000000000000000000000"));
  CHECK(is(std2::to_string(1e30f), "1000000000000000000000000000000"));
  CHECK(is(std2::to_string(-1.5e25), "-15000000000000000000000000"));
  CHECK(is(std2::to_string(FLT_MAX), "340282350000000000000000000000000000000"));
  CHECK(is(std2::to_string(0.0), "0"));
  CHECK(is(std2::to_string(-0.0), "-0"));
  CHECK(is(std2::to_string(1e-10), "0.0000000001"));
}

void unordered() safe {
  double nan = parse<double>("nan").or_panic();
  vector<double> a{nan, 1};
  vector<double> b{1, 2};
  CHECK(!(a < b));
  CHECK(!(b < a));
  CHECK(!(std2::pair<double, double>(nan, 1) < std2::pair<double, double>(1, 2)));
  CHECK(std2::pair<double, double>(1, 1) < std2::pair<double, double>(1, 2));
  CHECK((vector<double>{1} < b));
}

void times() safe {
  using std2::chrono::parse_utc;
  CHECK(parse_utc("2262-04-11T23:47:17+01:00").is_some());
  CHECK(parse_utc("2262-04-11T23:47:17Z").is_none());
  CHECK(parse_utc("1677-09-21T00:12:43-01:00").is_some());
  CHECK(parse_utc("1677-09-21T00:12:43Z").is_none());
  CHECK(parse_utc("2026-01-01T00:30:00+01:00").or_panic() == parse_utc("2025-12-31T23:30:00Z").or_panic());
}

struct counting_less {
  int calls;
  bool operator()(self^, const int^ a, const int^ b) safe {
    self->calls += 1;
    return *a < *b;
  }
};

void queue_with_state() safe {
  std2::priority_queue<int, counting_less> q(counting_less{0});
  mut q.push(1);
  mut q.push(3);
  mut q.push(2);
  CHECK((mut q.pop()).or_panic() == 3);
  CHECK((mut q.pop()).or_panic() == 2);
}

void atomics_wrap() safe {
  std2::atomic<int> a(INT_MAX);
  CHECK(++a == INT_MIN);
  CHECK(--a == INT_MAX);
  CHECK(a.add_fetch(1) == INT_MIN);
  CHECK(a.sub_fetch(1) == INT_MAX);
}

// '&' may mean something else for a function object.
struct own_address/(a) {
  int^/a hits;
  own_address* operator&(self^) noexcept safe { return nullptr; }
  void operator()(self^) safe { *self->hits += 1; }
};

void scoped_thread() safe {
  int hits = 0;
  std2::thread::scope(own_address{^hits});
  CHECK_EQ(hits, 1);
}

// The lock of a mutex whose guard was forgotten isn't used for another one.
void forgotten_guards() safe {
  for (int i = 0; i < 100; ++i) {
    {
      std2::mutex<int> m(1);
      std2::forget(m.lock());
      std2::shared_mutex<int> s(1);
      std2::forget(s.lock_shared());
    }
    std2::mutex<int> n(2);
    CHECK(n.try_lock().is_some());
    std2::shared_mutex<int> t(2);
    CHECK(t.try_lock().is_some());
  }
}

int main(int argc, char** argv) safe {
  parsing();
  printing();
  unordered();
  times();
  queue_with_state();
  atomics_wrap();
  scoped_thread();
  forgotten_guards();
  unsafe {
    auto old = std2::filesystem::last_write_time(std2::string_view(std2::slice_from_raw_parts(argv[1], std::strlen(argv[1]))));
    CHECK(old.or_panic() == std2::chrono::parse_utc("1905-01-01T00:00:00.25Z").or_panic());
  }
}
