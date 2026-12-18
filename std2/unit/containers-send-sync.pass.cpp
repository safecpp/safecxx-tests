// std2's containers are send and sync exactly when their elements are, so a
// vector or a map can be shared between threads behind a mutex or an arc; a
// container of rc or of cell is not. A type that holds a vector of itself
// (a tree, a JSON value) works too.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -fsanitize=thread %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

static_assert(std2::vector<int>~is_send && std2::vector<int>~is_sync);
static_assert(std2::vector<std2::string>~is_send);
static_assert(std2::deque<int>~is_send && std2::deque<int>~is_sync);
static_assert(std2::map<int, std2::string>~is_send && std2::map<int, std2::string>~is_sync);
static_assert(std2::set<int>~is_send);
static_assert(std2::unordered_map<int, std2::vector<int>>~is_send);
static_assert(std2::unordered_set<int>~is_sync);
static_assert(std2::stack<int>~is_send && std2::queue<int>~is_send);
static_assert(std2::priority_queue<int>~is_send);
static_assert(std2::optional<std2::vector<int>>~is_send);

static_assert(!(std2::vector<std2::rc<int>>~is_send));
static_assert(!(std2::vector<std2::rc<int>>~is_sync));
static_assert(std2::vector<std2::cell<int>>~is_send);
static_assert(!(std2::vector<std2::cell<int>>~is_sync));
static_assert(!(std2::map<int, std2::rc<int>>~is_send));
static_assert(!(std2::deque<int*>~is_send));

struct tree {
  int value;
  std2::vector<tree> children;
};
static_assert(tree~is_send && tree~is_sync);

struct local_tree {
  std2::rc<int> tag;
  std2::vector<local_tree> children;
};
static_assert(!(local_tree~is_send));

using shared_list = std2::arc<std2::mutex<std2::vector<int>>>;

void add_many(shared_list list, int base) safe {
  for (int i = 0; i < 500; ++i) {
    auto g = list->lock();
    std2::vector<int>^ v = mut g.borrow();
    mut v.push_back(base + i);
  }
}

int main() safe {
  std2::vector<int> empty{};
  shared_list list{ std2::mutex<std2::vector<int>>(rel empty) };
  std2::thread t1(add_many, cpy list, 0);
  std2::thread t2(add_many, cpy list, 1000);
  std2::thread t3(add_many, cpy list, 2000);
  t1 rel.join();
  t2 rel.join();
  t3 rel.join();

  auto g = list->lock();
  const std2::vector<int>^ v = ^const *g;
  CHECK_EQ(v.size(), 1500u);
  long sum = 0;
  for (std::size_t i = 0; i < v.size(); ++i) sum += v[i];
  CHECK_EQ(sum, 3L * (499 * 500 / 2) + 500L * 3000);
  return 0;
}
