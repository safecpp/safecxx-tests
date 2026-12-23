// What the newer algorithms and random_engine reject: shared slices where
// elements move, comparisons and keys that aren't safe, elements that can't be
// copied or compared, two borrows of one vector, a type uniform can't make,
// and a copied engine.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

bool not_safe(const int^ a, const int^ b);
int key_not_safe(const int^ a);

void shared(const std2::vector<int>^ v) safe {
  std2::random_engine rng(1);
  std2::nth_element(v->slice(), 0); // expected-error {{no matching function for call to 'nth_element'}}
  std2::partial_sort(v->slice(), 0); // expected-error {{no matching function for call to 'partial_sort'}}
  std2::sort_by_key(v->slice(), [](const int^ x) safe { return *x; }); // expected-error {{no matching function for call to 'sort_by_key'}}
  std2::swap_ranges(v->slice(), v->slice()); // expected-error {{no matching function for call to 'swap_ranges'}}
  std2::stable_partition(v->slice(), [](const int^ x) safe { return true; }); // expected-error {{no matching function for call to 'stable_partition'}}
  std2::shuffle(v->slice(), ^rng); // expected-error {{no matching function for call to 'shuffle'}}
}

void unsafe_functions() safe {
  std2::vector<int> v{1};
  std2::nth_element((mut v).slice(), 0, not_safe); // expected-error {{no matching function for call to 'nth_element'}}
  std2::sort_by_key((mut v).slice(), key_not_safe); // expected-error {{no matching function for call to 'sort_by_key'}}
  std2::is_sorted(v.slice(), not_safe); // expected-error {{no matching function for call to 'is_sorted'}}
  std2::min_by_key(v.iter(), [](const int^ const^ x) { return **x; }); // expected-error {{no matching function for call to 'min_by_key'}}
}

void overlapping() safe {
  std2::vector<int> v{1, 2};
  std2::swap_ranges((mut v).slice(), (mut v).slice()); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
}

struct unique {
  int n;
  unique(int i) safe : n(i) { }
  unique(unique const^) = delete;
};

void not_copyable() safe {
  std2::vector<unique> v{};
  std2::merge(v.slice(), v.slice(), [](const unique^ a, const unique^ b) safe { return a->n < b->n; }); // expected-error@*:* {{call to deleted constructor of 'unique'}}
}

void engine() safe {
  std2::random_engine rng(1);
  mut rng.uniform(false, true); // expected-error {{no matching member function for call to 'uniform'}}
  mut rng.uniform('a', 'z'); // expected-error {{no matching member function for call to 'uniform'}}
  mut rng.uniform(1, 2u); // expected-error {{no matching member function for call to 'uniform'}}
  auto twin = cpy rng; // expected-error {{call to deleted constructor of 'std2::random_engine'}}
  rng.next(); // expected-error {{calling non-const member function 'next' requires the object in the mutable context}}
}

void chosen_outlives() safe {
  std2::random_engine rng(1);
  std2::optional<const int^> p = .none;
  {
    std2::vector<int> v{1, 2};
    p = std2::choose(v.slice(), ^rng);
  } // expected-error {{cannot drop 'v' while it is borrowed}}
  std2::println(*p.or_panic());
}
