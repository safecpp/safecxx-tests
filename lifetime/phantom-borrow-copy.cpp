// A phantom mutable borrow gives a class the borrow's uniqueness, as a
// member of borrow type does: the class has no implicit copy or move, and
// is relocated. A phantom shared borrow leaves it copyable. This is what
// stops an iterator that hands out T^ from being copied.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

template<class T>
struct iter/(a) {
  T* p;
  T^/a __phantom_data;
};

static_assert(!__is_constructible(iter<int>, const iter<int>&));
static_assert(!__is_constructible(iter<int>, iter<int>&&));
static_assert(__is_trivially_copyable(iter<const int>));
static_assert(__is_constructible(iter<const int>, const iter<const int>&));

struct shared/(a) {
  int* p;
  const int^/a __phantom_data;
};
static_assert(__is_trivially_copyable(shared));

void use(iter<int> a, iter<const int> b) safe {
  iter<int> a2 = cpy a; // expected-error-re {{{{(call to (implicitly-)?deleted|no matching constructor)}}}}
  iter<const int> b2 = cpy b;
  iter<int> a3 = rel a;
}
