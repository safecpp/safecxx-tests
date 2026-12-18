// As in Circle 226 (std2::tuple), [[circle::no_unique_address_any]] on a
// member makes its empty members take no space; non-empty members keep their
// own storage, without reusing each other's tail padding.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

struct empty {};
struct empty2 {};
struct padded { long l; char c; };

template<class... Ts>
struct tup {
  [[circle::no_unique_address_any]] Ts... m;
};

static_assert(sizeof(tup<int, empty>) == sizeof(tup<int>));
static_assert(sizeof(tup<empty, int>) == sizeof(int));
static_assert(sizeof(tup<int, empty, empty2>) == sizeof(int));
// Circle 226 overlaps two empty members of the same type (size 1); the C++
// object model gives them distinct addresses, as for the built-in tuples.
static_assert(sizeof(tup<empty, empty>) == 2);
// The char starts after all of padded (offset 16), not in its tail padding.
static_assert(sizeof(tup<padded, char>) == sizeof(padded) + alignof(padded));

struct plain {
  int i;
  [[circle::no_unique_address_any]] empty e;
  [[circle::no_unique_address_any]] padded p;
  char c;
};
static_assert(sizeof(plain) == 3 * sizeof(long) + sizeof(long));
