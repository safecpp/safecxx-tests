// std2 additions a Rust-shaped port needs: copies of vector, map and box
// (Rust's Clone), vector comparisons, vector::pop_back/clear, string::push,
// to_string and parse
// (Rust's Display and str::parse for numbers), and optional's map,
// and_then and unwrap_or.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s

#feature on safety
#include <std2.h>

void print(std2::string_view label, const std2::string^ s) safe {
  unsafe { printf("%.*s [%.*s]\n", (int)label.size(), label.data(), (int)s.size(), s.data()); }
}

void show(std2::expected<double, std2::parse_error> r) safe {
  int error = -1;
  double value = 0;
  match(r) {
    .ok(v) => void(value = v);
    .err(e) => void(error = (int)e);
  };
  if (error < 0) unsafe { printf("ok %.17g\n", value); }
  else unsafe { printf("err %d\n", error); }
}

void show_int(std2::expected<int, std2::parse_error> r) safe {
  int error = -1;
  int value = 0;
  match(r) {
    .ok(v) => void(value = v);
    .err(e) => void(error = (int)e);
  };
  if (error < 0) unsafe { printf("ok %d\n", value); }
  else unsafe { printf("err %d\n", error); }
}

int main() safe {
  // Copies are independent of their originals.
  std2::vector<std2::string> words{};
  mut words.push_back(std2::string("a"));
  mut words.push_back(std2::string("b"));
  std2::vector<std2::string> copy = cpy words;
  mut copy.push_back(std2::string("c"));
  unsafe { printf("copy %zu %zu\n", words.size(), copy.size()); }
  // CHECK: copy 2 3
  print("first", words[0]);
  // CHECK: first [a]

  std2::map<std2::string, int> m{};
  mut m.insert(std2::string("x"), 1);
  std2::map<std2::string, int> m2 = cpy m;
  mut m2.insert(std2::string("y"), 2);
  unsafe { printf("map copy %zu %zu\n", m.size(), m2.size()); }
  // CHECK: map copy 1 2
  mut m2.clear();
  unsafe { printf("map clear %zu\n", m2.size()); }
  // CHECK: map clear 0

  std2::box<int> b(7);
  std2::box<int> b2 = cpy b;
  *mut b2 = 8;
  unsafe { printf("box %d %d\n", *b, *b2); }
  // CHECK: box 7 8

  // Vectors compare element-wise and order lexicographically, a prefix
  // first (Rust's PartialEq and Ord for Vec).
  std2::vector<int> v12{};
  mut v12.push_back(1);
  mut v12.push_back(2);
  std2::vector<int> v1 = cpy v12;
  mut v1.pop_back();
  std2::vector<int> v13 = cpy v1;
  mut v13.push_back(3);
  std2::vector<int> v12b = cpy v12;
  unsafe {
    printf("vec cmp %d %d %d %d %d %d\n", v12 == v12b, v12 == v13, v1 < v12,
           v12 < v1, v12 < v13, v13 < v12);
  }
  // CHECK: vec cmp 1 0 1 0 1 0
  std2::vector<std2::string> words2 = cpy words;
  unsafe { printf("vec str %d\n", words == words2); }
  // CHECK: vec str 1

  // pop_back returns the last element; clear drops them all.
  std2::optional<std2::string> last = mut copy.pop_back();
  std2::string popped = (rel last).unwrap_or(std2::string("none"));
  print("pop", popped);
  // CHECK: pop [c]
  mut copy.clear();
  std2::optional<std2::string> none = mut copy.pop_back();
  unsafe { printf("cleared %zu %d\n", copy.size(), none.is_none()); }
  // CHECK: cleared 0 1

  // push appends a character as UTF-8.
  std2::string s{};
  mut s.push(U'a');
  mut s.push(U'é');
  mut s.push(U'€');
  mut s.push(U'\U0001F600');
  unsafe { printf("push %zu\n", s.size()); }
  // CHECK: push 10

  // to_string writes numbers as Rust's Display does.
  print("int", std2::to_string(-42));
  // CHECK: int [-42]
  print("u64", std2::to_string(18446744073709551615ull));
  // CHECK: u64 [18446744073709551615]
  print("f1", std2::to_string(1.0));
  // CHECK: f1 [1]
  print("f2", std2::to_string(0.1));
  // CHECK: f2 [0.1]
  print("f3", std2::to_string(1e21));
  // CHECK: f3 [1000000000000000000000]
  print("f4", std2::to_string(-0.0));
  // CHECK: f4 [-0]
  print("nan", std2::to_string(0.0 / 0.0));
  // CHECK: nan [NaN]
  print("inf", std2::to_string(-1.0 / 0.0));
  // CHECK: inf [-inf]
  print("bool", std2::to_string(true));
  // CHECK: bool [true]

  // parse reads the whole text, as Rust's str::parse.
  show(std2::parse<double>("3.25"));
  // CHECK: ok 3.25
  show(std2::parse<double>("+1e3"));
  // CHECK: ok 1000
  show(std2::parse<double>("1e400"));
  // CHECK: ok inf
  show(std2::parse<double>("INF"));
  // CHECK: ok inf
  show(std2::parse<double>("1.5x"));
  // CHECK: err 1
  show(std2::parse<double>(""));
  // CHECK: err 0
  show(std2::parse<double>("nan(1)"));
  // CHECK: err 1
  show_int(std2::parse<int>("-17"));
  // CHECK: ok -17
  show_int(std2::parse<int>("+5"));
  // CHECK: ok 5
  show_int(std2::parse<int>("99999999999"));
  // CHECK: err 2
  show_int(std2::parse<int>("+-1"));
  // CHECK: err 1
  show_int(std2::parse<int>("1.0"));
  // CHECK: err 1

  // optional's map, and_then and unwrap_or.
  std2::optional<int> some = .some(20);
  std2::optional<int> empty = .none;
  int mapped = (rel some).map([](int x) safe { return x + 1; }).unwrap_or(-1);
  int mapped_none = (rel empty).map([](int x) safe { return x + 1; }).unwrap_or(-1);
  std2::optional<int> three = .some(3);
  int chained = (rel three).and_then([](int x) safe -> std2::optional<int> {
    if (x > 2) return .some(x * 10);
    return .none;
  }).unwrap_or(-1);
  unsafe { printf("optional %d %d %d\n", mapped, mapped_none, chained); }
  // CHECK: optional 21 -1 30
  return 0;
}
