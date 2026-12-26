// What the views and consumers of views-adaptors.pass.cpp reject: borrows
// that their results keep alive, writing through peek, a lambda's borrow
// while the view is alive, and views and consumers given iterators or items
// they don't accept.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

namespace views = std2::views;

// peek's result borrows the peekable, so it can't be stepped meanwhile.
void peek_then_next() safe {
  std2::vector<int> v{1, 2};
  auto pk = views::peekable(v.iter());
  auto p = mut pk.peek();
  mut pk.next(); // expected-error {{cannot mutably borrow 'pk' while it is mutably borrowed}}
  auto q = cpy p;
}

// A peeked mutable item can't be written through the shared look.
void peek_is_shared() safe {
  std2::vector<int> v{1, 2};
  auto pk = views::peekable(mut v.iter());
  auto p = mut pk.peek();
  match (p) {
    .some(x) => (void)(**x = 5); // expected-error {{cannot write to '**p.some': it is reached through a shared borrow}}
    .none => (void)0;
  };
}

// What to<vector>, min and find_if give borrows the source.
void collected_keeps_borrow() safe {
  std2::vector<int> v{1, 2};
  std2::vector<const int^> r = std2::to<std2::vector>(v.iter());
  mut v.push_back(3); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int y = *r[0];
}

void min_keeps_borrow() safe {
  std2::vector<int> v{1, 2};
  std2::optional<const int^> m = std2::min(v.iter());
  mut v.clear(); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int y = *(rel m).or_panic();
}

void find_keeps_borrow() safe {
  std2::vector<int> v{1, 2};
  std2::optional<const int^> f = std2::find_if(v.iter(), [](const int^ const^ x) safe -> bool { return **x == 2; });
  drp v; // expected-error {{cannot drop 'v' while it is borrowed}}
  int y = *(rel f).or_panic();
}

void flat_map_keeps_borrow() safe {
  std2::vector<std2::vector<int>> vv{};
  auto it = views::flat_map(vv.iter(), [](const std2::vector<int>^ w) safe { return w.iter(); });
  mut vv.clear(); // expected-error {{cannot mutably borrow 'vv' while it is borrowed}}
  mut it.next();
}

// A reversed view of mutable borrows is the one mutable borrow.
void reverse_mut_twice() safe {
  std2::vector<int> v{1, 2};
  auto a = views::reverse(mut v.iter());
  auto b = mut v.iter(); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  mut a.next();
}

// What a predicate borrows stays borrowed while the view is alive.
void predicate_borrow() safe {
  std2::vector<int> v{1, 2};
  int calls = 0;
  auto f = views::take_while(v.iter(), [c = ^mut calls](const int^ const^ x) mutable safe -> bool { ++*c; return true; });
  calls = 5; // expected-error {{cannot write to 'calls' while it is mutably borrowed}}
  mut f.next();
}

void wrong_inputs() safe {
  std2::vector<int> v{1, 2};
  // take can't be stepped from the back.
  auto a = views::reverse(views::take(v.iter(), 1)); // expected-error {{no matching function for call to 'reverse'}}
  // join needs items that are iterators.
  auto b = views::join(v.iter()); // expected-error {{no matching function for call to 'join'}}
  // sum and product take numbers, not bool or characters.
  bool c = std2::sum(views::transform(v.iter(), [](const int^ x) safe -> bool { return true; })); // expected-error {{no matching function for call to 'sum'}}
  char d = std2::product(views::transform(v.iter(), [](const int^ x) safe -> char { return 'a'; })); // expected-error {{no matching function for call to 'product'}}
}

// A container type that names its element type must match the items.
// expected-error@std2/core.h:* {{to<C> makes a vector, deque, set, flat_set or unordered_set of the items, a map, flat_map or unordered_map from pairs, or a string from characters or string views; for a container of borrows, name only the template: to<std2::vector>(it)}}
void wrong_container() safe {
  std2::vector<int> v{1, 2};
  std2::vector<int> c = std2::to<std2::vector<int>>(v.iter());
}

// stride's step and next_back of an adaptor that has none.
void no_next_back() safe {
  std2::vector<int> v{1, 2};
  auto t = views::stride(v.iter(), 2);
  mut t.next_back(); // expected-error {{no member named 'next_back'}}
}
