// Range-based for over a std2 iterator whose items can't be assigned (as
// std2::thread): the choice holding each item has no assignment operator, so
// each 'next' result replaces '__next' by destroying it and initializing it
// from the call in place, as Circle relocates a prvalue into the target of
// an assignment. Each payload is relocated into the loop variable (no move
// constructor runs), so every item is destroyed exactly once and '__next'
// is not destroyed again after its payload left.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

namespace std2 {
template<class T>
choice optional {
  default none,
  [[safety::unwrap]] some(T)
};

interface iterator {
  typename item_type;
  optional<item_type> next(self^) safe;
};

interface make_iter {
  typename iter_type;
  typename iter_mut_type;
  typename into_iter_type;

  iter_type      iter(const self^) safe;
  iter_mut_type  iter(self^) safe;
  into_iter_type iter(self) safe;
};
} // namespace std2

int live_destroyed = 0;
int live_sum = 0;
int all_destroyed = 0;

// Movable, not copyable or assignable. A moved-from item holds -1.
struct Item {
  int v;
  Item(int v) : v(v) { }
  Item(Item&& o) : v(o.v) { o.v = -1; }
  Item(const Item&) = delete;
  Item& operator=(Item&&) = delete;
  ~Item() {
    ++all_destroyed;
    if (v >= 0) {
      ++live_destroyed;
      live_sum += v;
    }
  }
};

struct Gen { int cur; int end; };

impl Gen : std2::iterator {
  using item_type = Item;
  std2::optional<Item> next(self^) safe override {
    if (self->cur == self->end)
      return .none;
    unsafe { return .some(Item(self->cur++)); }
  }
};

struct Items { int n; };

impl Items : std2::make_iter {
  using iter_type = Gen;
  using iter_mut_type = Gen;
  using into_iter_type = Gen;
  iter_type iter(const self^) safe override { return Gen{0, self->n}; }
  iter_mut_type iter(self^) safe override { return Gen{0, self->n}; }
  into_iter_type iter(self) safe override { return Gen{0, self.n}; }
};

// A range with a destructor that iter(self) moves into its iterator: a
// prvalue range is relocated into iter(self), so it is destroyed once, by
// the iterator, and not again as the loop's temporary.
int owned_destroyed = 0;

struct Owned {
  int n;
  ~Owned() safe { unsafe { ++owned_destroyed; } }
};

struct OwnedGen {
  Owned o;
  int cur;
};

impl OwnedGen : std2::iterator {
  using item_type = Item;
  std2::optional<Item> next(self^) safe override {
    if (self->cur == self->o.n)
      return .none;
    unsafe { return .some(Item(self->cur++)); }
  }
};

impl Owned : std2::make_iter {
  using iter_type = Gen;
  using iter_mut_type = Gen;
  using into_iter_type = OwnedGen;
  iter_type iter(const self^) safe override { return Gen{0, self->n}; }
  iter_mut_type iter(self^) safe override { return Gen{0, self->n}; }
  into_iter_type iter(self) safe override { return OwnedGen{rel self, 0}; }
};

template<class R>
int sum_template(R r) {
  int s = 0;
  for (Item i : r)
    s += i.v;
  return s;
}

int main() {
  int s = 0;
  for (Item i : Items{4})
    s += i.v;
  if (s != 0 + 1 + 2 + 3) return 1;
  // Each item once, as the loop variable.
  if (live_destroyed != 4 || live_sum != 6 || all_destroyed != 4) return 2;

  live_destroyed = live_sum = all_destroyed = 0;
  Items r{3};
  for (Item i : r) {
    if (i.v == 1)
      continue;
    s += i.v;
  }
  if (live_destroyed != 3 || all_destroyed != 3) return 3;

  live_destroyed = all_destroyed = 0;
  if (sum_template(Items{5}) != 10) return 4;
  if (live_destroyed != 5 || all_destroyed != 5) return 5;

  // Leaving the loop early: the item in the loop variable is destroyed by
  // the body's scope, and '__next' isn't destroyed again.
  live_destroyed = all_destroyed = 0;
  for (Item i : Items{5})
    if (i.v == 2)
      break;
  if (live_destroyed != 3 || all_destroyed != 3) return 6;

  live_destroyed = all_destroyed = 0;
  s = 0;
  for (Item i : Owned{3})
    s += i.v;
  if (s != 3 || live_destroyed != 3) return 7;
  if (owned_destroyed != 1) return 8;
  return 0;
}
