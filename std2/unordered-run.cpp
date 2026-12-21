// std2::hash, unordered_map and unordered_set: insertion and replacement,
// lookup, removal, growth through several rehashes, iteration, copies, and
// each key and value dropped exactly once.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s

#feature on safety
#include <std2.h>

struct Noisy {
  int id;
  explicit Noisy(int i) safe : id(i) { }
  ~Noisy() safe { unsafe { printf("drop %d\n", id); } }
};

// A key type of the program's own, with its hash.
struct Point {
  int x;
  int y;
  bool operator==(self const^, Point const^ rhs) safe { return self->x == rhs->x && self->y == rhs->y; }
};

template<>
struct std2::hash<Point> {
  std::size_t operator()(self, const Point^ p) noexcept safe {
    return std2::hash<long>()((long)p->x * 31 + p->y);
  }
};

int value_or(std2::optional<const int^> v, int fallback) safe {
  return match(v) -> int { .some(x) => *x; .none => fallback; };
}

int main() safe {
  // Hashes are equal for equal keys and differ for these different ones.
  std2::string a("key");
  std2::string b("key");
  std2::string c("kez");
  std2::string_view av = a;
  int one = 1;
  int two = 2;
  unsafe {
    printf("hash %d %d %d %d\n", std2::hash<std2::string>()(a) == std2::hash<std2::string>()(b),
           std2::hash<std2::string>()(a) == std2::hash<std2::string>()(c),
           std2::hash<std2::string>()(a) == std2::hash<std2::string_view>()(av),
           std2::hash<int>()(one) == std2::hash<int>()(two));
  }
  // CHECK: hash 1 0 1 0

  std2::unordered_map<std2::string, int> m{};
  unsafe { printf("empty %d %d %d\n", m.empty(), m.contains_key(a), value_or(m.get(a), -1)); }
  // CHECK: empty 1 0 -1
  bool fresh = mut m.insert(std2::string("one"), 1).is_none();
  mut m.insert(std2::string("two"), 2);
  int old = mut m.insert(std2::string("one"), 11).or_panic();
  std2::string k1("one");
  std2::string k2("two");
  std2::string k3("three");
  unsafe { printf("insert %d %d %zu %d %d %d\n", fresh, old, m.size(), value_or(m.get(k1), -1), value_or(m.get(k2), -1), value_or(m.get(k3), -1)); }
  // CHECK: insert 1 1 2 11 2 -1
  match(mut m.get_mut(k2)) { .some(v) => void(*v = 22); .none => void(); };
  int removed = mut m.remove(k1).or_panic();
  bool missing = mut m.remove(k1).is_none();
  unsafe { printf("remove %d %d %zu %d %d\n", removed, missing, m.size(), m.contains_key(k1), value_or(m.get(k2), -1)); }
  // CHECK: remove 11 1 1 0 22

  // Many keys: the table rehashes several times and loses nothing.
  std2::unordered_map<int, int> squares{};
  for (int i = 0; i < 1000; ++i) mut squares.insert(i, i * i);
  bool all = squares.size() == 1000;
  for (int i = 0; i < 1000; ++i)
    if (value_or(squares.get(i), -1) != i * i) all = false;
  int absent = 1000;
  for (int i = 0; i < 1000; i += 2) mut squares.remove(i);
  bool odd_left = squares.size() == 500;
  for (int i = 0; i < 1000; ++i)
    if (squares.contains_key(i) != (i % 2 == 1)) odd_left = false;
  unsafe { printf("many %d %d %d\n", all, squares.contains_key(absent), odd_left); }
  // CHECK: many 1 0 1

  // Iteration visits every entry once.
  long sum = 0;
  std::size_t seen = 0;
  auto it = squares.iter();
  for (;;) {
    auto e = mut it.next();
    if (e.is_none()) break;
    const std2::map_entry<int, int>^ entry = (rel e).or_panic();
    sum += entry->key;
    ++seen;
  }
  unsafe { printf("iter %zu %ld\n", seen, sum); }
  // CHECK: iter 500 250000

  // A copy is independent.
  std2::unordered_map<std2::string, int> copy = cpy m;
  mut copy.insert(std2::string("extra"), 5);
  mut copy.clear();
  unsafe { printf("copy %zu %zu %d\n", m.size(), copy.size(), value_or(copy.get(k2), -1)); }
  // CHECK: copy 1 0 -1

  // A key type with its own hash.
  std2::unordered_map<Point, int> grid{};
  mut grid.insert(Point{1, 2}, 12);
  mut grid.insert(Point{2, 1}, 21);
  Point p{2, 1};
  Point q{3, 3};
  unsafe { printf("points %d %d\n", value_or(grid.get(p), -1), value_or(grid.get(q), -1)); }
  // CHECK: points 21 -1

  std2::unordered_set<std2::string> s{};
  bool s1 = mut s.insert(std2::string("x"));
  bool s2 = mut s.insert(std2::string("y"));
  bool s3 = mut s.insert(std2::string("x"));
  std2::string x("x");
  std2::string z("z");
  unsafe { printf("set %d %d %d %zu %d %d\n", s1, s2, s3, s.size(), s.contains(x), s.contains(z)); }
  // CHECK: set 1 1 0 2 1 0
  bool r1 = mut s.remove(x);
  bool r2 = mut s.remove(x);
  unsafe { printf("set remove %d %d %zu %d\n", r1, r2, s.size(), s.empty()); }
  // CHECK: set remove 1 0 1 0

  // Values are dropped once: on replacement, on removal, and with the map.
  {
    std2::unordered_map<int, Noisy> n{};
    for (int i = 0; i < 20; ++i) mut n.insert(i, Noisy(i));
    unsafe { printf("replacing\n"); }
    {
      std2::optional<Noisy> was = mut n.insert(7, Noisy(70));
    }
    // CHECK: replacing
    // CHECK-NEXT: drop 7
    unsafe { printf("removing\n"); }
    for (int i = 0; i < 20; ++i)
      if (i != 7 && i != 3) { std2::optional<Noisy> gone = mut n.remove(i); }
    // CHECK: removing
    // CHECK-COUNT-18: drop {{[0-9]+}}
    unsafe { printf("leaving %zu\n", n.size()); }
    // CHECK-NEXT: leaving 2
  }
  // CHECK-DAG: drop 70
  // CHECK-DAG: drop 3
  unsafe { printf("end\n"); }
  // CHECK: end
  // CHECK-NOT: drop
  return 0;
}
