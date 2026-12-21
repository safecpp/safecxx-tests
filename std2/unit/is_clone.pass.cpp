// std2::is_clone_v, which says whether a container copy may copy a T: true
// for ordinary values and shared borrows, false for mutable borrows, and for
// a std2 container what it is for the container's elements. A container's
// copy exists exactly when the trait holds.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using std2::is_clone_v;

static_assert(is_clone_v<int>);
static_assert(is_clone_v<std2::string>);
static_assert(is_clone_v<const int^>);
static_assert(!is_clone_v<int^>);
static_assert(std2::is_clone<int>::value);
static_assert(!std2::is_clone<int^>::value);

// A container asks its elements.
static_assert(is_clone_v<std2::box<int>>);
static_assert(!is_clone_v<std2::box<int^>>);
static_assert(is_clone_v<std2::vector<int>>);
static_assert(!is_clone_v<std2::vector<int^>>);
static_assert(is_clone_v<std2::deque<int>>);
static_assert(!is_clone_v<std2::deque<int^>>);
static_assert(is_clone_v<std2::queue<int>>);
static_assert(!is_clone_v<std2::queue<int^>>);
static_assert(is_clone_v<std2::set<int>>);
static_assert(!is_clone_v<std2::set<int^>>);
static_assert(is_clone_v<std2::unordered_set<int>>);
static_assert(!is_clone_v<std2::unordered_set<int^>>);

// Keys and values both count.
static_assert(is_clone_v<std2::map_entry<int, int>>);
static_assert(!is_clone_v<std2::map_entry<int^, int>>);
static_assert(!is_clone_v<std2::map_entry<int, int^>>);
static_assert(is_clone_v<std2::map<int, std2::string>>);
static_assert(!is_clone_v<std2::map<int, int^>>);
static_assert(!is_clone_v<std2::map<int^, int>>);
static_assert(is_clone_v<std2::unordered_map<int, std2::string>>);
static_assert(!is_clone_v<std2::unordered_map<int, int^>>);
static_assert(!is_clone_v<std2::unordered_map<int^, int>>);
static_assert(is_clone_v<std2::pair<int, const int^>>);
static_assert(!is_clone_v<std2::pair<int, int^>>);

// Through nesting.
static_assert(is_clone_v<std2::vector<std2::map<int, std2::vector<std2::string>>>>);
static_assert(!is_clone_v<std2::vector<std2::map<int, std2::vector<int^>>>>);
static_assert(!is_clone_v<std2::unordered_map<int, std2::deque<std2::box<int^>>>>);

// The copy constructor is there when the trait holds, and only then.
template<class T>
concept copies = requires(const T^ t) { T(cpy *t); };

static_assert(copies<std2::vector<int>>);
static_assert(!copies<std2::vector<int^>>);
static_assert(copies<std2::deque<int>>);
static_assert(!copies<std2::deque<int^>>);
static_assert(copies<std2::queue<int>>);
static_assert(!copies<std2::queue<int^>>);
static_assert(copies<std2::set<int>>);
static_assert(!copies<std2::set<int^>>);
static_assert(copies<std2::map<int, int>>);
static_assert(!copies<std2::map<int, int^>>);
static_assert(copies<std2::unordered_map<int, int>>);
static_assert(!copies<std2::unordered_map<int, int^>>);
static_assert(copies<std2::unordered_set<int>>);
static_assert(!copies<std2::unordered_set<int^>>);
static_assert(copies<std2::map_entry<int, int>>);
static_assert(!copies<std2::map_entry<int, int^>>);

// A copy is independent of the original, at every level of nesting.
void nested_copy() safe {
  std2::vector<std2::map<int, std2::vector<std2::string>>> outer{};
  std2::map<int, std2::vector<std2::string>> m{};
  std2::vector<std2::string> words{};
  mut words.push_back(std2::string("a"));
  mut m.insert(1, rel words);
  mut outer.push_back(rel m);
  auto copy = cpy outer;
  int one = 1;
  mut (mut (mut copy[0]).get_mut(one).or_panic()).push_back(std2::string("b"));
  CHECK_EQ(copy[0].get(one).or_panic().size(), 2u);
  CHECK_EQ(outer[0].get(one).or_panic().size(), 1u);
}

int main() safe {
  nested_copy();
  return 0;
}
