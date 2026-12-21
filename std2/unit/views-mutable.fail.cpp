// A view over mutable borrows can't be copied, since two copies would yield
// the same element twice: naming one as the range of a ranged-for is an
// error that says what to write instead. views::by_ref borrows the view
// mutably while its items are in use, and transform's items keep the source
// borrowed.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

namespace views = std2::views;

bool even(int^ const^ x) safe { return **x % 2 == 0; }

// expected-error@*:* {{a view over mutable borrows can't be copied: iterate it with 'rel v', or with 'views::by_ref(^v)' to keep it}}
// expected-error@*:* {{call to implicitly-deleted copy constructor}}
void named() safe {
  std2::vector<int> v{1, 2};
  auto t = views::filter(mut v.iter(), even);
  for (int^ x : t) { }
}

void by_ref_borrows() safe {
  std2::vector<int> v{1, 2};
  auto t = views::filter(mut v.iter(), even);
  auto r = views::by_ref(^t);
  auto u = rel t; // expected-error {{cannot relocate 't' while it is mutably borrowed}}
  for (int^ x : rel r) { }
}

struct point { int x; int y; };
const int^ y_of(const point^ p) safe { return ^const p->y; }

void projection_keeps_source() safe {
  std2::vector<point> ps{};
  mut ps.push_back(point{1, 2});
  std2::vector<const int^> ys = std2::to_vector(views::transform(ps.iter(), y_of));
  mut ps.clear(); // expected-error {{cannot mutably borrow 'ps' while it is borrowed}}
  int y = *ys[0];
}
