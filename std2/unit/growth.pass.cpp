// Adding elements in small pieces takes linear time: each operation that adds
// to a vector or a deque at least doubles the capacity when it has to grow.
//
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using std2::vector;

// How often the capacity changes while `add` is called 1000 times.
template<class C, class F>
int growths(C^ c, const F^ add) safe {
  int n = 0;
  size_t cap = c.capacity();
  for (int i = 0; i < 1000; ++i) {
    (*add)(c, i);
    if (c.capacity() != cap) ++n;
    cap = c.capacity();
  }
  CHECK(c.size() == 1000);
  return n;
}

int main() safe {
  vector<int> v{};
  CHECK(growths(^v, ^const [](vector<int>^ v, int i) safe { mut v.append_range(^const [int; 1]{i}); }) <= 11);
  for (int i = 0; i < 1000; ++i) CHECK(v[i] == i);

  vector<int> w{};
  CHECK(growths(^w, ^const [](vector<int>^ v, int i) safe { mut v.append(vector<int>{i}); }) <= 11);
  CHECK(w == v);

  vector<int> front{};
  CHECK(growths(^front, ^const [](vector<int>^ v, int i) safe { mut v.insert_range(0, ^const [int; 1]{i}); }) <= 11);
  CHECK(front[0] == 999);
  CHECK(front[999] == 0);

  vector<int> r{};
  CHECK(growths(^r, ^const [](vector<int>^ v, int i) safe { mut v.resize(i + 1, i); }) <= 11);
  CHECK(r == v);

  std2::deque<int> d{};
  CHECK(growths(^d, ^const [](std2::deque<int>^ d, int i) safe { mut d.resize(i + 1, i); }) <= 11);

  // Elements with a copy constructor are copied one by one.
  vector<std2::string> words{};
  vector<std2::string> two{};
  mut two.push_back(std2::string("a"));
  mut two.push_back(std2::string("b"));
  for (int i = 0; i < 3; ++i) mut words.append_range(two.slice());
  CHECK(words.size() == 6);
  CHECK(words[5] == std2::string_view("b"));

  // Nothing to add leaves the vector as it is.
  vector<int> none{};
  mut v.append_range(none.slice());
  CHECK(v.size() == 1000);
  CHECK(none.empty());
}
