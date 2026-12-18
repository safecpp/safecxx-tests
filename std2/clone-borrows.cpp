// Copying a box, vector or map needs elements that copy through a shared
// borrow, Rust's `T: Clone`: a mutable borrow doesn't, directly or inside
// another container, and the copy is refused where it is written. Shared
// borrows copy.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

static_assert(std2::is_clone_v<int>);
static_assert(std2::is_clone_v<const int^>);
static_assert(!std2::is_clone_v<int^>);
static_assert(!std2::is_clone_v<std2::box<std2::box<int^>>>);
static_assert(!std2::is_clone_v<std2::vector<std2::map<int, int^>>>);
static_assert(std2::is_clone_v<std2::map<std2::string, std2::vector<int>>>);

void shared(const int^ r) safe {
  std2::box<const int^> a(r);
  std2::box<const int^> b = cpy a;
  std2::vector<const int^> v{};
  mut v.push_back(r);
  std2::vector<const int^> w = cpy v;
}

void mutable_box(int^ r) safe {
  std2::box<int^> a(r);
  std2::box<int^> b = cpy a; // expected-error {{call to deleted constructor of 'std2::box<int ^>'}}
}

void nested_box(std2::box<std2::box<int^>> a) safe {
  std2::box<std2::box<int^>> b = cpy a; // expected-error {{call to deleted constructor}}
}

void mutable_vector(std2::vector<int^> v) safe {
  std2::vector<int^> w = cpy v; // expected-error {{no matching constructor}}
}

void mutable_map(std2::map<int, int^> m) safe {
  std2::map<int, int^> n = cpy m; // expected-error {{no matching constructor}}
}
