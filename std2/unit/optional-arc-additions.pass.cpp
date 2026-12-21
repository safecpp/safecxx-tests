// optional: replace, insert, get_or_insert, and_, or_, zip. arc::get_mut:
// a mutable borrow only when the arc is the single reference, with no other
// arc and no weak reference, also while another thread makes and drops weak
// references.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -fsanitize=thread %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;
using opt_int = std2::optional<int>;
using opt_str = std2::optional<std2::string>;

void optionals() safe {
  opt_str a = .some(std2::string("a"));
  opt_str old = mut a.replace(std2::string("b"));
  CHECK((rel old).or_panic().str() == sv("a"));
  opt_str none = .none;
  CHECK(mut none.replace(std2::string("x")).is_none());
  CHECK((rel none).or_panic().str() == sv("x"));

  {
    std2::string^ r = mut a.insert(std2::string("c"));
    mut r.append(sv("!"));
  }
  CHECK((rel a).or_panic().str() == sv("c!"));

  opt_int empty = .none;
  {
    int^ g = mut empty.get_or_insert(5);
    mut *g += 1;
  }
  {
    int^ g = mut empty.get_or_insert(100);
    CHECK_EQ(*g, 6);
  }

  CHECK_EQ(opt_int(.some(1)).and_(opt_int(.some(2))).or_panic(), 2);
  CHECK(opt_int(.none).and_(opt_int(.some(2))).is_none());
  CHECK(opt_int(.some(1)).and_(opt_str(.none)).is_none());
  CHECK_EQ(opt_int(.some(1)).or_(opt_int(.some(3))).or_panic(), 1);
  CHECK_EQ(opt_int(.none).or_(opt_int(.some(3))).or_panic(), 3);
  CHECK(opt_int(.none).or_(opt_int(.none)).is_none());

  auto both = opt_int(.some(1)).zip(opt_str(.some(std2::string("s"))));
  std2::pair<int, std2::string> p = (rel both).or_panic();
  CHECK_EQ(p.first, 1);
  CHECK(p.second.str() == sv("s"));
  CHECK(opt_int(.none).zip(opt_str(.some(std2::string("s")))).is_none());
  CHECK(opt_int(.some(1)).zip(opt_str(.none)).is_none());
}

void churn(std2::arc<std2::string> other, const std2::atomic<bool>^ stop) safe {
  while (!stop.load()) {
    auto w = other.downgrade();
    auto up = w.upgrade();
    CHECK(up.is_some());
  }
}

void arcs() safe {
  std2::arc<std2::string> p(std2::string("one"));
  mut p.get_mut().or_panic().append(sv("!"));
  CHECK(p->str() == sv("one!"));

  {
    std2::arc<std2::string> q = cpy p;
    CHECK(mut p.get_mut().is_none());
  }
  CHECK(mut p.get_mut().is_some());

  {
    auto w = p.downgrade();
    CHECK(mut p.get_mut().is_none());
    CHECK_EQ(p.weak_count(), 1u);
  }
  CHECK(mut p.get_mut().is_some());
  CHECK_EQ(p.weak_count(), 0u);
}

struct shared_stop {
  std2::atomic<bool> stop;
};

void churn_thread(std2::arc<std2::string> other, std2::arc<shared_stop> s) safe {
  churn(rel other, ^const s->stop);
}

void arcs_threaded() safe {
  std2::arc<std2::string> p(std2::string("shared"));
  std2::arc<shared_stop> s(shared_stop{ std2::atomic<bool>(false) });
  std2::thread t(churn_thread, cpy p, cpy s);
  // The other thread holds an arc the whole time, so this arc is never the
  // only reference however the weak count moves.
  for (int i = 0; i < 20000; ++i)
    CHECK(mut p.get_mut().is_none());
  s->stop.store(true);
  t rel.join();
  CHECK(mut p.get_mut().is_some());
}

int main() safe {
  optionals();
  arcs();
  arcs_threaded();
  return 0;
}
