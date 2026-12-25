// std2::box<dyn I>: conversions from a box and from a value, calls, containers
// of different types, destruction through the method table, over-aligned and
// empty objects, objects that hold borrows, send, and the impls box forwards.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t

#include "Inputs/check.h"

#feature on safety

using std2::box;
using std2::string;
using std2::vector;

int live = 0;

interface shape {
  int area(const self^) safe;
  void grow(self^, int by) safe;
  int twice(const self^) safe { return 2 * self.area(); }
};

struct square { int side; };
impl square : shape {
  int area(const self^) safe override { return self->side * self->side; }
  void grow(self^, int by) safe override { self->side += by; }
};

// Owns memory, and counts its live objects.
struct counted {
  string name;
  explicit counted(string n) safe : name(rel n) { unsafe { live += 1; } }
  ~counted() safe { unsafe { live -= 1; } }
};
impl counted : shape {
  int area(const self^) safe override { return static_cast<int>(self->name.size()); }
  void grow(self^, int by) safe override {
    for (int i : by) mut self->name.append(std2::string_view("x"));
  }
};

struct alignas(128) wide { int n; };
impl wide : shape {
  int area(const self^) safe override { return self->n; }
  void grow(self^, int by) safe override { self->n += by; }
};

struct nothing {};
impl nothing : shape {
  int area(const self^) safe override { return 0; }
  void grow(self^, int by) safe override {}
};

void conversions() safe {
  box<dyn shape> a = box<square>(square{3});
  CHECK_EQ(a->area(), 9);
  CHECK_EQ(a->twice(), 18);
  mut a->grow(1);
  CHECK_EQ((*a).area(), 16);
  a = box<dyn shape>(square{5});
  CHECK_EQ(a->area(), 25);
  a = box<counted>(counted(string("four")));
  CHECK_EQ(a->area(), 4);
  mut a->grow(3);
  CHECK_EQ(a->area(), 7);
  unsafe { CHECK_EQ(live, 1); }
  a = box<wide>(wide{11});
  unsafe { CHECK_EQ(live, 0); }
  CHECK_EQ(a->area(), 11);
  a = box<nothing>(nothing{});
  CHECK_EQ(a->area(), 0);
}

int total(const [box<dyn shape>; dyn]^ all) safe {
  int sum = 0;
  for (const box<dyn shape>^ s : all) sum += (*s)->area();
  return sum;
}

box<dyn shape> make(int kind) safe {
  if (kind == 0) return box<square>(square{2});
  return box<counted>(counted(string("abc")));
}

void in_a_container() safe {
  {
    vector<box<dyn shape>> all{};
    mut all.push_back(make(0));
    mut all.push_back(make(1));
    mut all.push_back(box<wide>(wide{10}));
    mut all.push_back(box<dyn shape>(counted(string("abcde"))));
    CHECK_EQ(total(all.slice()), 4 + 3 + 10 + 5);
    unsafe { CHECK_EQ(live, 2); }
    box<dyn shape> taken = mut all.remove(1);
    CHECK_EQ(taken->area(), 3);
    unsafe { CHECK_EQ(live, 2); }
  }
  unsafe { CHECK_EQ(live, 0); }
}

// An object that holds a borrow of a local variable.
struct view/(a) { const int^/a p; };
impl view : shape {
  int area(const self^) safe override { return *self->p; }
  void grow(self^, int by) safe override {}
};
auto wrap/(a)(const int^/a p) safe -> box<dyn shape/a> {
  return box<view>(view{p});
}
void holds_a_borrow() safe {
  int n = 8;
  box<dyn shape> b = wrap(^const n);
  CHECK_EQ(b->area(), 8);
}

// The impls that box forwards to its object.
void forwarded() safe {
  box<dyn std2::display> d = box<int>(42);
  CHECK(std2::format("{}", d) == std2::string_view("42"));
  d = box<string>(string("text"));
  CHECK(std2::format("{}", d) == std2::string_view("text"));
}

void send() safe {
  box<dyn shape + send> s = box<square>(square{3});
  static_assert(box<dyn shape + send>~is_send);
  static_assert(!box<dyn shape>~is_send);
  static_assert(!box<dyn shape + send>~is_sync);
  box<dyn shape> plain = rel s;
  CHECK_EQ(plain->area(), 9);
}

void raw() safe {
  box<dyn shape> b = box<counted>(counted(string("leak")));
  dyn shape* p = (rel b).leak();
  unsafe { box<dyn shape> again = box<dyn shape>(p); }
  CHECK_EQ(again->area(), 4);
  std2::optional<box<dyn shape>> none = .none;
  static_assert(sizeof(none) == 2 * sizeof(void*));
}

int main() {
  conversions();
  in_a_container();
  holds_a_borrow();
  forwarded();
  send();
  raw();
  CHECK_EQ(live, 0);
}
