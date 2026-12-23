// std2::views iota, repeat, single, empty, chunk, slide and zip of three.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace views = std2::views;
using ints = std2::vector<int>;

void iota() safe {
  CHECK(std2::to<ints>(views::iota(2, 5)) == ints{2, 3, 4});
  CHECK(std2::to<ints>(views::iota(5, 5)).empty());
  CHECK(std2::to<ints>(views::iota(5, 2)).empty());
  CHECK(std2::to<ints>(views::reverse(views::iota(0, 3))) == ints{2, 1, 0});
  CHECK(std2::to<ints>(views::take(views::iota(7), 2)) == ints{7, 8});
  // Up to the ends of the type.
  int n = 0;
  for (signed char c : views::iota(static_cast<signed char>(-128), 127)) n += c;
  CHECK(n == -255);
  unsigned char last = 0;
  for (unsigned char c : views::take(views::iota(static_cast<unsigned char>(250)), 6)) last = c;
  CHECK(last == 255);
  std::size_t total = 0;
  for (std::size_t i : views::iota(std::size_t(0), 4)) total += i;
  CHECK(total == 6);
}

void repeat() safe {
  CHECK(std2::to<ints>(views::repeat(4, 3)) == ints{4, 4, 4});
  CHECK(std2::to<ints>(views::repeat(4, 0)).empty());
  CHECK(std2::to<ints>(views::take(views::repeat(1), 2)) == ints{1, 1});
  // Each item is a copy of its own.
  std2::vector<std2::string> v{};
  for (std2::string s : views::repeat(std2::string("ab"), 2)) mut v.push_back(rel s);
  CHECK(std2::join(v.iter(), "-").str() == "ab-ab");
}

void single() safe {
  CHECK(std2::to<ints>(views::single(9)) == ints{9});
  CHECK(std2::to<ints>(views::empty<int>()).empty());
  CHECK(std2::to<ints>(views::concat(views::single(1), views::single(2))) == ints{1, 2});
  // An item that is a borrow keeps its lifetime.
  int x = 3;
  for (const int^ p : views::single(^const x)) CHECK(*p == 3);
}

void chunk() safe {
  std2::vector<ints> v = std2::to<std2::vector<ints>>(views::chunk(views::iota(0, 5), 2));
  CHECK(v.size() == 3);
  CHECK(v[0] == ints{0, 1} && v[1] == ints{2, 3} && v[2] == ints{4});
  CHECK(std2::to<std2::vector<ints>>(views::chunk(views::iota(0, 4), 2)).size() == 2);
  auto none = views::chunk(views::empty<int>(), 2);
  CHECK((mut none.next()).is_none());
}

void slide() safe {
  std2::vector<ints> v = std2::to<std2::vector<ints>>(views::slide(views::iota(0, 4), 3));
  CHECK(v.size() == 2);
  CHECK(v[0] == ints{0, 1, 2} && v[1] == ints{1, 2, 3});
  auto none = views::slide(views::iota(0, 2), 3);
  CHECK((mut none.next()).is_none());
}

void zip() safe {
  ints a{1, 2, 3};
  std2::vector<std2::string> b{};
  mut b.push_back(std2::string("x"));
  mut b.push_back(std2::string("yy"));
  int sum = 0;
  for ((const int^, const std2::string^, int) t : views::zip(a.iter(), b.iter(), views::iota(10)))
    sum += *t.0 * static_cast<int>(t.1.size()) * t.2;
  CHECK(sum == 1 * 1 * 10 + 2 * 2 * 11);
  // With mutable borrows, which the items can only be relocated with.
  auto z = views::zip(mut a.iter(), views::iota(0), views::repeat(100));
  for (int i : views::iota(0, 3)) {
    (int^, int, int) t = (mut z.next()).or_panic();
    *t.0 += t.1 + t.2 + i - i;
  }
  CHECK((mut z.next()).is_none());
  CHECK(a == ints{101, 103, 105});
}

int main() safe {
  iota();
  repeat();
  single();
  chunk();
  slide();
  zip();
}
