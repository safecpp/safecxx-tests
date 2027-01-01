// std2::box<base>: a box of a derived class converts to a box of its base,
// with virtual calls, destruction through the virtual destructor, a base at
// an offset, over-aligned and class-allocated objects, abstract and concrete
// bases, and send.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t

#include "Inputs/check.h"
#include <cstdlib>

#feature on safety

using std2::box;
using std2::string;
using std2::vector;

int live = 0;

struct shape {
  virtual int area() const safe = 0;
  virtual void grow(int by) safe {}
  virtual ~shape() safe {}
};

struct square : shape {
  int side;
  explicit square(int s) safe : side(s) {}
  int area() const safe override { return side * side; }
  void grow(int by) safe override { side += by; }
};

struct counted final : shape {
  string name;
  explicit counted(string n) safe : name(rel n) { unsafe { live += 1; } }
  ~counted() safe override { unsafe { live -= 1; } }
  int area() const safe override { return static_cast<int>(name.size()); }
};

struct alignas(128) wide final : shape {
  int n;
  explicit wide(int n) safe : n(n) {}
  int area() const safe override { return n; }
};

// The shape is not at the start of the object.
struct other {
  virtual int id() const safe { return 1; }
  virtual ~other() safe {}
};
struct second final : other, shape {
  string text;
  explicit second(string t) safe : text(rel t) {}
  int area() const safe override { return static_cast<int>(text.size()); }
};

// Allocated and freed by the class's own functions, which the virtual
// destructor finds.
int pooled = 0;
struct pool final : shape {
  int n;
  explicit pool(int n) safe : n(n) {}
  int area() const safe override { return n; }
  static void* operator new(std::size_t size, const std::nothrow_t&) noexcept safe {
    unsafe { ++pooled; }
    unsafe { return std::malloc(size); }
  }
  static void operator delete(void* p) noexcept {
    --pooled;
    std::free(p);
  }
};

void conversions() safe {
  box<shape> a = box<square>(square(3));
  CHECK_EQ(a->area(), 9);
  mut a->grow(1);
  CHECK_EQ((*a).area(), 16);
  a = box<counted>(counted(string("four")));
  CHECK_EQ(a->area(), 4);
  unsafe { CHECK_EQ(live, 1); }
  a = box<shape>(wide(11));
  unsafe { CHECK_EQ(live, 0); }
  CHECK_EQ(a->area(), 11);
  a = box<second>(second(string("a longer text than a small string")));
  CHECK_EQ(a->area(), 33);
  a = box<pool>(pool(7));
  unsafe { CHECK_EQ(pooled, 1); }
  CHECK_EQ(a->area(), 7);
  a = box<square>(square(1));
  unsafe { CHECK_EQ(pooled, 0); }
}

box<shape> make(int kind) safe {
  if (kind == 0) return box<square>(square(2));
  return box<counted>(counted(string("abc")));
}

void in_a_container() safe {
  {
    vector<box<shape>> all{};
    mut all.push_back(make(0));
    mut all.push_back(make(1));
    mut all.push_back(box<wide>(wide(10)));
    int sum = 0;
    for (const box<shape>^ s : all.slice()) sum += (*s)->area();
    CHECK_EQ(sum, 17);
    std2::unique_ptr<shape> maybe = .some(mut all.remove(1));
    CHECK(maybe.is_some());
    unsafe { CHECK_EQ(live, 1); }
  }
  unsafe { CHECK_EQ(live, 0); }
}

// A base that isn't abstract can also be the object itself.
struct node {
  int n;
  explicit node(int n) safe : n(n) {}
  virtual int value() const safe { return n; }
  virtual ~node() safe {}
};
struct twice : node {
  explicit twice(int n) safe : node(n) {}
  int value() const safe override { return 2 * n; }
};
void concrete() safe {
  box<node> a(node(4));
  CHECK_EQ(a->value(), 4);
  a = box<node>(twice(4));
  CHECK_EQ(a->value(), 8);
}

// The class promises for those derived from it.
struct [[unsafe::send(true)]] job {
  virtual int run() safe = 0;
  virtual ~job() safe {}
};
struct sum final : job {
  int a, b;
  sum(int a, int b) safe : a(a), b(b) {}
  int run() safe override { return a + b; }
};
constexpr void send() safe {
  static_assert(box<job>~is_send);
  static_assert(!box<job>~is_sync);
  static_assert(!box<shape>~is_send);
  static_assert(box<counted>~is_send);
  static_assert(box<int>~is_send && box<int>~is_sync);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(send);

int main() {
  conversions();
  in_a_container();
  concrete();
  send();
  CHECK_EQ(live, 0);
}
