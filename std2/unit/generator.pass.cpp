// std2::generator: values in order, laziness, the end, ranged-for, borrowed
// and owned parameters, adaptors, and that what the coroutine holds is
// destroyed exactly once wherever the generator is dropped.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t
// RUN: %safecxx -std=c++20 -g -O2 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t.opt
// RUN: %t.opt

#include "Inputs/check.h"

#feature on safety

using unit::counted;
using unit::live;

std2::generator<int>/static count(int from, int to) safe {
  for (; from != to; ++from) co_yield from;
}

void values() safe {
  auto g = count(3, 5);
  CHECK((mut g.next()).or_panic() == 3);
  CHECK((mut g.next()).or_panic() == 4);
  CHECK((mut g.next()).is_none());
  // It stays at the end.
  CHECK((mut g.next()).is_none());

  auto none = count(1, 1);
  CHECK((mut none.next()).is_none());
}

void ranged_for() safe {
  int sum = 0;
  for (int i : count(0, 5)) sum += i;
  CHECK_EQ(sum, 10);
  auto g = count(0, 100);
  for (int i : rel g) {
    if (i == 3) break;
    sum += i;
  }
  CHECK_EQ(sum, 13);
}

// Nothing runs until the first next.
std2::generator<int> notes(std2::vector<int>^ log) safe {
  mut log->push_back(1);
  co_yield 10;
  mut log->push_back(2);
  co_yield 20;
  mut log->push_back(3);
}

void lazy() safe {
  std2::vector<int> log{};
  {
    auto g = notes(^log);
    (void)mut g.next();
    (void)mut g.next();
  }
  CHECK_EQ(log.size(), 2u);
  { auto g = notes(^log); }
  CHECK_EQ(log.size(), 2u);
}

auto borrowed/(a)(const std2::vector<counted>^/a v) safe
    -> std2::generator<const counted^/a>/a {
  for (const counted^ c : v) co_yield c;
}

void borrows() safe {
  {
    std2::vector<counted> v{};
    mut v.push_back(counted(1));
    mut v.push_back(counted(2));
    int sum = 0;
    for (const counted^ c : borrowed(^const v)) sum += c->value;
    CHECK_EQ(sum, 3);
    // An item outlives the generator that gave it.
    auto g = borrowed(^const v);
    const counted^ kept = (mut g.next()).or_panic();
    drp g;
    CHECK_EQ(kept->value, 1);
  }
  CHECK_EQ(live(), 0);
}

std2::generator<counted>/static owning(counted a, std2::vector<counted> rest,
                                       bool give_first) safe {
  counted local(100);
  if (give_first) co_yield rel a;
  for (counted c : rel rest) co_yield rel c;
  co_yield rel local;
}

std2::vector<counted> pair() safe {
  std2::vector<counted> v{};
  mut v.push_back(counted(2));
  mut v.push_back(counted(3));
  return rel v;
}

// Dropped after each number of steps, from never started to finished.
void dropped(int steps, bool give_first) safe {
  {
    auto g = owning(counted(1), pair(), give_first);
    int sum = 0;
    for (int i = 0; i < steps; ++i)
      match (mut g.next()) {
        .some(rel c) => { sum += c.value; }
        .none => { sum += 0; }
      };
    if (steps >= 4) CHECK_EQ(sum, give_first ? 106 : 105);
  }
  CHECK_EQ(live(), 0);
}

// A member of a parameter relocated out on one path.
struct two {
  counted a;
  counted b;
};

std2::generator<counted>/static halves(two t, bool first) safe {
  if (first) co_yield rel t.a;
  co_yield counted(9);
}

void partly_relocated() safe {
  for (int steps = 0; steps < 4; ++steps)
    for (int first = 0; first < 2; ++first) {
      {
        auto g = halves(two{counted(1), counted(2)}, first == 1);
        for (int i = 0; i < steps; ++i) (void)mut g.next();
      }
      CHECK_EQ(live(), 0);
    }
}

// A borrow of a local is held across a suspension.
std2::generator<int>/static over_local() safe {
  std2::vector<int> v{4, 5, 6};
  for (int^ x : ^v) {
    *x += 1;
    co_yield *x;
  }
  co_yield static_cast<int>(v.size());
}

void local_borrow() safe {
  int sum = 0;
  for (int i : over_local()) sum += i;
  CHECK_EQ(sum, 21);
}

template<class T>
auto pairs(T x) safe -> std2::generator<T>/static {
  co_yield cpy x;
  co_yield rel x;
}

// A generator that runs others.
std2::generator<int>/static nested(int depth) safe {
  co_yield depth;
  if (depth == 0) co_return;
  for (int i : nested(depth - 1)) co_yield i;
  for (int i : nested(depth - 1)) co_yield i;
}

void templates_and_nesting() safe {
  int n = 0;
  for (std2::string s : pairs(std2::string("a string too long for a small buffer")))
    n += static_cast<int>(s.size());
  CHECK_EQ(n, 72);
  int calls = 0;
  for (int i : nested(4)) calls += 1 + 0 * i;
  CHECK_EQ(calls, 31);
}

// It is an iterator, so the adaptors take it.
template<class I+>
requires(impl<I, std2::iterator>)
int total(I it) safe {
  int sum = 0;
  while (true) {
    match (impl<I, std2::iterator>::next(^it)) {
      .some(x) => { sum += x; }
      .none => { return sum; }
    };
  }
}

// A lambda without captures can be a coroutine.
void lambda() safe {
  auto squares = [](int n) safe -> std2::generator<int>/static {
    for (int i = 0; i < n; ++i) co_yield i * i;
  };
  int sum = 0;
  for (int i : squares(4)) sum += i;
  CHECK_EQ(sum, 14);
}

// The generator is relocated; its coroutine stays where it is.
void relocated() safe {
  auto g = over_local();
  (void)mut g.next();
  std2::vector<std2::generator<int>/static> all{};
  mut all.push_back(rel g);
  CHECK((mut all[0].next()).or_panic() == 6);
}

int main() safe {
  values();
  ranged_for();
  lazy();
  borrows();
  for (int steps = 0; steps < 7; ++steps) {
    dropped(steps, true);
    dropped(steps, false);
  }
  partly_relocated();
  local_borrow();
  templates_and_nesting();
  lambda();
  relocated();
  CHECK_EQ(total(count(0, 5)), 10);
}
