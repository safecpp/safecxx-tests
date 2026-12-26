// The iterators of the ordered containers reversed with views::reverse,
// shared, over a range and consuming, and the consuming iterators of the hash
// containers and deque as the range of a for. The number returned says which
// loop went wrong.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#feature on safety
#include <std2.h>
int main() safe {
  std2::map<int, int> m{};
  std2::set<int> s{};
  std2::flat_map<int, int> f{};
  std2::flat_set<int> g{};
  std2::unordered_map<int, int> u{};
  std2::deque<int> d{};
  for (int i = 0; i < 300; ++i) {
    mut m.insert(i, i);
    mut s.insert(i);
    mut f.insert(i, i);
    mut g.insert(i);
    mut u.insert(i, i);
    mut d.push_back(i);
  }

  int sum = 0;
  int i = 300;
  for (const std2::map_entry<int, int>^ e : std2::views::reverse(m.iter())) if (e->key != --i) return 1;
  i = 20;
  for (const std2::map_entry<int, int>^ e : std2::views::reverse(m.range(10, 20))) if (e->key != --i) return 2;
  i = 300;
  for (const int^ k : std2::views::reverse(s.iter())) if (*k != --i) return 3;
  i = 300;
  for (const int^ k : std2::views::reverse(g.iter())) if (*k != --i) return 4;
  i = 300;
  for (const int^ k : std2::views::reverse(f.keys())) if (*k != --i) return 5;
  i = 300;
  for (int k : std2::views::reverse((rel s).into_iter())) if (k != --i) return 6;
  i = 300;
  for (std2::map_entry<int, int> e : std2::views::reverse((rel m).into_iter())) if (e.key != --i) return 7;
  i = 300;
  for (std2::map_entry<int, int> e : std2::views::reverse((rel f).into_iter())) if (e.key != --i) return 8;
  for (std2::map_entry<int, int> e : (rel u).into_iter()) sum += e.key;
  for (int x : (rel d).into_iter()) sum += x;
  if (sum != 89700) return 9;
  return 0;
}
