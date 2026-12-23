// arc::try_unwrap and make_mut while other threads drop their arcs and
// upgrade weak references: at most one thread takes the value, no upgrade
// sees a value that was taken, and a write is never seen by another owner.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using text = std2::string;
using sv = std2::string_view;

void take(std2::arc<text> a, std2::arc<std2::atomic<int>> taken) safe {
  if ((rel a).try_unwrap().is_ok()) taken->fetch_add(1);
}

void watch(std2::arc<text>::weak w) safe {
  while (true) {
    auto up = w.upgrade();
    if (up.is_none()) return;
    CHECK((rel up).or_panic()->str() == sv("value"));
  }
}

void write(std2::arc<text> a) safe {
  text^ t = mut a.make_mut();
  CHECK(t.str() == sv("value"));
  mut t.append(sv("!"));
  CHECK(a->str() == sv("value!"));
}

int main() safe {
  for (int i = 0; i < 300; ++i) {
    std2::arc<text> a(text("value"));
    std2::arc<std2::atomic<int>> taken(std2::atomic<int>(0));
    std2::thread w(watch, a.downgrade());
    std2::thread x(take, cpy a, cpy taken);
    std2::thread y(take, rel a, cpy taken);
    x rel.join();
    y rel.join();
    w rel.join();
    CHECK(taken->load() <= 1);

    std2::arc<text> b(text("value"));
    auto weak = b.downgrade();
    std2::thread p(write, cpy b);
    std2::thread q(write, rel b);
    p rel.join();
    q rel.join();
    CHECK(weak.upgrade().is_none());
  }
  return 0;
}
