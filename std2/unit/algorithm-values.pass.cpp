// std2 algorithms on values: swap, min, max, clamp, exchange and the less
// ordering type.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void swap() safe {
  int a = 1;
  int b = 2;
  std2::swap(^a, ^b);
  CHECK_EQ(a, 2);
  CHECK_EQ(b, 1);
  // Values that own memory exchange their buffers; nothing is copied.
  std2::string x("left");
  std2::string y("a much longer string on the right");
  const char* x_data = x.data();
  const char* y_data = y.data();
  std2::swap(^x, ^y);
  CHECK(x.data() == y_data);
  CHECK(y.data() == x_data);
  CHECK(y == std2::string_view("left"));
  {
    unit::counted c(1);
    unit::counted d(2);
    int before = unit::copies();
    std2::swap(^c, ^d);
    CHECK_EQ(c.value, 2);
    CHECK_EQ(d.value, 1);
    CHECK_EQ(unit::copies(), before);
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
  // Two elements of different vectors.
  std2::vector<int> v { 1, 2 };
  std2::vector<int> w { 3, 4 };
  std2::swap(mut v[0], mut w[1]);
  CHECK_EQ(v[0], 4);
  CHECK_EQ(w[1], 1);
}

// A value with a key that orders it and a tag that tells equal ones apart.
struct keyed {
  int key;
  int tag;
  bool operator<(self const^, keyed const^ rhs) safe { return self->key < rhs->key; }
};

void min_and_max() safe {
  CHECK_EQ(std2::min(3, 5), 3);
  CHECK_EQ(std2::min(5, 3), 3);
  CHECK_EQ(std2::max(3, 5), 5);
  CHECK_EQ(std2::max(5, 3), 5);
  CHECK_EQ(std2::min(-1, -1), -1);
  CHECK_EQ(std2::max(2.5, 1.5), 2.5);
  // Equal values give the first argument, for both.
  CHECK_EQ(std2::min(keyed{1, 10}, keyed{1, 20}).tag, 10);
  CHECK_EQ(std2::max(keyed{1, 10}, keyed{1, 20}).tag, 10);
  // Owning values: the one not returned is dropped.
  std2::string longer = std2::max(std2::string("apple"), std2::string("pear"));
  CHECK(longer == std2::string_view("pear"));
  {
    unit::counted smaller = std2::min(unit::counted(4), unit::counted(2));
    CHECK_EQ(smaller.value, 2);
    CHECK_EQ(unit::live(), 1);
    unit::counted larger = std2::max(unit::counted(4), unit::counted(2));
    CHECK_EQ(larger.value, 4);
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
}

void clamp() safe {
  CHECK_EQ(std2::clamp(5, 0, 10), 5);
  CHECK_EQ(std2::clamp(-5, 0, 10), 0);
  CHECK_EQ(std2::clamp(15, 0, 10), 10);
  CHECK_EQ(std2::clamp(0, 0, 10), 0);
  CHECK_EQ(std2::clamp(10, 0, 10), 10);
  CHECK_EQ(std2::clamp(3, 7, 7), 7);          // equal bounds
  CHECK_EQ(std2::clamp(0.5, 0.0, 1.0), 0.5);
  // A value equivalent to a bound is returned itself, not the bound.
  CHECK_EQ(std2::clamp(keyed{1, 1}, keyed{1, 2}, keyed{5, 3}).tag, 1);
  CHECK_EQ(std2::clamp(keyed{0, 1}, keyed{1, 2}, keyed{5, 3}).tag, 2);
  CHECK_EQ(std2::clamp(keyed{9, 1}, keyed{1, 2}, keyed{5, 3}).tag, 3);
  {
    unit::counted c = std2::clamp(unit::counted(50), unit::counted(1), unit::counted(9));
    CHECK_EQ(c.value, 9);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

void exchange() safe {
  int x = 1;
  CHECK_EQ(std2::exchange(^x, 2), 1);
  CHECK_EQ(x, 2);
  std2::string s("old");
  std2::string was = std2::exchange(^s, std2::string("new"));
  CHECK(was == std2::string_view("old"));
  CHECK(s == std2::string_view("new"));
  {
    unit::counted c(1);
    int before = unit::copies();
    unit::counted old = std2::exchange(^c, unit::counted(2));
    CHECK_EQ(old.value, 1);
    CHECK_EQ(c.value, 2);
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ(unit::copies(), before);
  }
  CHECK_EQ(unit::live(), 0);
}

void less() safe {
  std2::less<int> order { };
  int one = 1;
  int two = 2;
  CHECK(order(one, two));
  CHECK(!order(two, one));
  CHECK(!order(one, one));
  std2::less<std2::string> text_order { };
  std2::string a("a");
  std2::string b("b");
  CHECK(text_order(a, b));
  CHECK(!text_order(b, a));
}

int main() safe {
  swap();
  min_and_max();
  clamp();
  exchange();
  less();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
