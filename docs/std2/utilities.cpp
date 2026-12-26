// The examples of spec/std2-guide/utilities.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: swap
void swap_values() safe {
  string a("left");
  string b("right");
  swap(^a, ^b);
  assert(a == "right" && b == "left");
}

// example: replace
void replace_value() safe {
  string s("first");
  string old = replace(^s, string("second"));
  assert(old == "first" && s == "second");
}

// example: exchange
void exchange_value() safe {
  int next_id = 7;
  int id = exchange(^next_id, 8);
  assert(id == 7 && next_id == 8);
}

// example: manually_drop setup
struct noisy/(a) {
  int^/a drops;
  explicit noisy(int^/a d) safe : drops(d) { }
  ~noisy() safe { *drops += 1; }
};

// example: manually_drop
void make_manually_drop() safe {
  int drops = 0;
  { noisy n(^drops); }
  assert(drops == 1);
  { manually_drop<noisy> m{noisy(^drops)}; }
  assert(drops == 1);  // the destructor of the second one didn't run
}

// example: get
void get() safe {
  manually_drop<int> m(5);
  assert(*m.get() == 5);
}

// example: destroy
void destroy() safe {
  int drops = 0;
  {
    manually_drop<noisy> m{noisy(^drops)};
    unsafe { mut m.destroy(); }  // once, and 'm' isn't used after it
  }
  assert(drops == 1);
}

// example: forget
void forget_value() safe {
  int drops = 0;
  forget(noisy(^drops));
  assert(drops == 0);
}

// example: pair
void make_a_pair() safe {
  pair<int, string> p(1, string("one"));
  pair<int, string> q = cpy p;
  string name = rel p.second;  // takes one member out of 'p'
  assert(q.first == 1 && name == "one");
}

// example: first and second
void pair_members() safe {
  pair<int, string> p(1, string("one"));
  mut p.first = 2;
  mut p.second.append("!");
  assert(p.first == 2 && p.second == "one!");
}

// example: make_pair
void call_make_pair() safe {
  auto p = make_pair(3, 4.5);  // a pair<int, double>
  assert(p.first == 3 && p.second == 4.5);
}

// example: operator== of pair
void equal_pairs() safe {
  assert(make_pair(1, 2) == make_pair(1, 2));
  assert(make_pair(1, 2) != make_pair(1, 3));
}

// example: operator< of pair
void less_pairs() safe {
  assert(make_pair(1, 9) < make_pair(2, 0));
  assert(make_pair(1, 3) >= make_pair(1, 2));
}

// example: language tuples
void language_tuples() safe {
  (int, string) t = (1, string("one"));
  mut t.0 += 1;
  assert(t.0 == 2 && t.1 == "one");
}

// example: comparing tuples
void compare_tuples() safe {
  assert((1, 2.5) == (1, 2.5));
  assert((1, 2.5) < (1, 3.5));
  assert((2, 0.0) >= (1, 3.5));
}

// example: tuple
void library_tuple() safe {
  tuple<int, int> a{1, 2};
  tuple<int, int> b{1, 3};
  assert(compare(a, b) == ordering::less);
}

// example: clone
void clone_tuple() safe {
  tuple<int, string> a{1, string("one")};
  tuple<int, string> b = a.clone();
  assert(a.eq(b));
}

// example: eq
void eq() safe {
  tuple<int, double> a{1, 2.5};
  tuple<int, double> b{1, 2.5};
  assert(a.eq(b));
}

// example: cmp
void cmp() safe {
  tuple<int, int> a{1, 9};
  tuple<int, int> b{2, 0};
  assert(a.cmp(b) == ordering::less);  // the first members decide
}

// example: hash of tuple
void tuple_hash() safe {
  tuple<int, int> a{1, 2};
  tuple<int, int> b{1, 2};
  assert(a.hash() == b.hash());
}

// example: from setup
struct fahrenheit { double degrees; };
struct celsius { double degrees; };

impl celsius : from<fahrenheit> {
  static celsius from(fahrenheit f) safe override {
    return celsius{(f.degrees - 32) * 5 / 9};
  }
};

// example: from
void implement_from() safe {
  celsius c = into<celsius>(fahrenheit{212});
  assert(c.degrees == 100);
}

// example: into
void call_into() safe {
  long n = into<long>(5);
  string s = into<string>(string_view("text"));
  box<int> b = into<box<int>>(7);
  assert(n == 5 && s == "text" && *b == 7);
}

// example: less
void call_less() safe {
  less<int> before;
  assert(before(1, 2) && !before(2, 1));
}

// example: hash
void call_hash() safe {
  string s("key");
  string_view view = "key";
  assert(hash<string>()(s) == hash<string_view>()(view));
}

// example: hash of your own type setup
struct point {
  int x;
  int y;
};

impl point : hashable {
  std::size_t hash(const self^) safe override {
    return std2::hash<(int, int)>()((self->x, self->y));
  }
};

// example: hash of your own type
void hash_point() safe {
  assert(hash<point>()(point{1, 2}) == hash<point>()(point{1, 2}));
}
// end

int main() {
  swap_values(); replace_value(); exchange_value(); make_manually_drop(); get();
  destroy(); forget_value(); make_a_pair(); pair_members(); call_make_pair(); equal_pairs();
  less_pairs(); language_tuples(); compare_tuples(); library_tuple();
  clone_tuple(); eq(); cmp(); tuple_hash(); implement_from(); call_into();
  call_less(); call_hash(); hash_point();
}
