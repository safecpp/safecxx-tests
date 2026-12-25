// What a pointer to a slice, which is an address and a length, is refused:
// 'delete', the attributes and builtins for a single address, and a match
// whose value would be a slice. Comparing null ones is a constant expression.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

using S = [int; dyn];

constexpr const S* null = nullptr;
static_assert(null == nullptr);
static_assert(!(null != (const S*)nullptr));

void deleted(S* p) {
  delete p; // expected-error {{cannot delete expression of type}}
  delete[] p; // expected-error {{cannot delete expression of type}}
}

__attribute__((returns_nonnull)) S* f1(); // expected-warning {{only applies to return values that are pointers}}
__attribute__((malloc)) S* f2(); // expected-warning {{only applies to return values that are pointers}}
__attribute__((assume_aligned(16))) S* f3(); // expected-warning {{only applies to return values that are pointers}}
void f4(__attribute__((noescape)) S* p); // expected-warning {{only applies to pointer arguments}}

bool aligned(S* p) { return __builtin_is_aligned(p, 16); } // expected-error {{operand of type}}
bool swapped(S** p, S* q) { return __sync_bool_compare_and_swap(p, q, q); } // expected-error {{must be a pointer}}

int value(int c, const S^ a) safe {
  return (match(c) { 0 => *a; _ => *a; })[0]; // expected-error {{incomplete type}}
}
