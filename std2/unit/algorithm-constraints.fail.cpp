// Calls the algorithms reject by their constraints: a comparison or a
// predicate that is not safe, filling or copying elements that can't be
// copied, and numeric functions given a type they aren't defined for. Only
// the errors are checked; the notes that explain each one name lines of
// std2.h.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

bool before(const int^ a, const int^ b) { return *a < *b; }
bool odd(const int^ x) { return *x % 2 != 0; }

void comparison_not_safe() safe {
  std2::vector<int> v { 2, 1 };
  std2::sort(mut v.slice(), before); // expected-error {{no matching function for call to 'sort'}}
  std2::sort(mut v.slice(), [](const int^ a, const int^ b) { return *a < *b; }); // expected-error {{no matching function for call to 'sort'}}
  std2::stable_sort(mut v.slice(), before); // expected-error {{no matching function for call to 'stable_sort'}}
  std2::partition(mut v.slice(), odd); // expected-error {{no matching function for call to 'partition'}}
}

struct unordered { int value; };

void element_without_order() safe {
  std2::vector<unordered> v { };
  std2::sort(mut v.slice()); // expected-error@*:* {{invalid operands to binary expression ('const unordered' and 'const unordered')}}
}

void uncopyable_elements(std2::vector<int^>^ v, std2::vector<int^>^ w, const int^^ r) safe {
  std2::fill(v.slice(), r); // expected-error {{no matching function for call to 'fill'}}
  std2::copy(w.slice(), v.slice()); // expected-error {{no matching function for call to 'copy'}}
}

void numeric_types() safe {
  auto a = std2::checked_add(true, false); // expected-error {{no matching function for call to 'checked_add'}}
  auto b = std2::checked_add(1.5, 2.5); // expected-error {{no matching function for call to 'checked_add'}}
  auto c = std2::wrapping_mul(1.0f, 2.0f); // expected-error {{no matching function for call to 'wrapping_mul'}}
  int d = std2::popcount(-1); // expected-error {{no matching function for call to 'popcount'}}
  int e = std2::countl_zero(5); // expected-error {{no matching function for call to 'countl_zero'}}
  auto f = std2::rotl(1.0, 1); // expected-error {{no matching function for call to 'rotl'}}
  auto g = std2::byteswap(1L); // expected-error {{no matching function for call to 'byteswap'}}
  auto h = std2::gcd(1.0, 2.0); // expected-error {{no matching function for call to 'gcd'}}
  auto i = std2::checked_add(1, 2L); // expected-error {{no matching function for call to 'checked_add'}}
}
