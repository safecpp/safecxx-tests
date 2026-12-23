// thread::spawn and join_handle::join; a dropped handle's result is destroyed
// once.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

struct tracked {
  std2::arc<std2::atomic<int>> drops;
  tracked(std2::arc<std2::atomic<int>> d) safe : drops(rel d) { }
  ~tracked() safe { ++*drops; }
};

int length(std2::string s) safe { return static_cast<int>(s.size()); }

int main() safe {
  // A function, a lambda, arguments that are relocated, and a result that
  // owns memory.
  auto a = std2::thread::spawn(length, std2::string("four"));
  auto b = std2::thread::spawn([](int n, std2::vector<int> v) safe {
    for (int i = 0; i < n; ++i) mut v.push_back(i);
    return rel v;
  }, 1000, std2::vector<int>{-1});
  CHECK_EQ((rel a).join(), 4);
  std2::vector<int> v = (rel b).join();
  CHECK_EQ(v.size(), 1001u);
  CHECK_EQ(v[1000], 999);

  // A failure is a result like any other.
  auto c = std2::thread::spawn([]() safe -> std2::expected<int, std2::string> {
    return .err(std2::string("no"));
  });
  CHECK((rel c).join().err_or_panic().str() == "no");

  std2::vector<std2::join_handle<long>> handles{};
  for (long i : std2::views::iota(0L, 8L))
    mut handles.push_back(std2::thread::spawn([i]() safe {
      long sum = 0;
      for (long j = i * 1000; j < (i + 1) * 1000; ++j) sum += j;
      return sum;
    }));
  long total = 0;
  for (std2::join_handle<long> h : (rel handles).into_iter()) total += (rel h).join();
  CHECK_EQ(total, 31996000L);

  // One result is joined and one handle dropped, before or after its thread
  // ends; each result is destroyed once.
  std2::arc<std2::atomic<int>> drops(std2::atomic<int>(0));
  {
    auto kept = std2::thread::spawn([d = cpy drops]() safe { return tracked(cpy d); });
    tracked t = (rel kept).join();
    CHECK_EQ(drops->load(), 0);
    auto dropped = std2::thread::spawn([d = cpy drops]() safe { return tracked(cpy d); });
  }
  while (drops->load() < 2) std2::this_thread::yield();
  std2::this_thread::sleep_for(std2::chrono::milliseconds(10));
  CHECK_EQ(drops->load(), 2);
}
