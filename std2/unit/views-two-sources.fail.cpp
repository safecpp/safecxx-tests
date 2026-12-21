// views::zip and views::concat keep both sources borrowed, each through its
// own lifetime: neither source can change while the adaptor or an item taken
// from it is in use, and each source is free again once its own items are
// no longer used.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

namespace views = std2::views;

void first_changed() safe {
  std2::vector<int> v{};
  std2::vector<int> w{};
  auto z = views::zip(v.iter(), w.iter()); // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(1); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  (void)std2::count(rel z); // expected-note {{borrow later used here}}
}

void second_changed() safe {
  std2::vector<int> v{};
  std2::vector<int> w{};
  auto z = views::concat(v.iter(), w.iter()); // expected-note {{shared borrow of 'w' created here}}
  mut w.push_back(1); // expected-error {{cannot mutably borrow 'w' while it is borrowed}}
  (void)std2::count(rel z); // expected-note {{borrow later used here}}
}

int item_outlives_source() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  const int^ first;
  {
    std2::vector<int> w{};
    mut w.push_back(2);
    auto z = views::zip(v.iter(), w.iter()); // expected-note {{shared borrow of 'w' created here}}
    std2::pair<const int^, const int^> p = (mut z.next()).or_panic();
    first = p.second;
  } // expected-error {{cannot drop 'w' while it is borrowed}}
  return *first; // expected-note {{borrow later used here}}
}

// The item borrowed from the first source does not keep the second borrowed.
int lifetimes_are_separate() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  std2::vector<int> w{};
  mut w.push_back(2);
  const int^ first;
  {
    auto z = views::zip(v.iter(), w.iter());
    std2::pair<const int^, const int^> p = (mut z.next()).or_panic();
    first = p.first;
  }
  mut w.push_back(3);
  return *first;
}
