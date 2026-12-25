// A borrow of a polymorphic class may refer to an object of a derived class,
// whose virtual functions use members the base doesn't have. So it is send or
// sync only if the class is final or says that the derived classes are.
// REQUIRES: safecxx, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

struct base { virtual int get() const safe { return 0; } };
struct counter : base {
  std2::cell<int> n;
  counter() safe : n(0) {}
  int get() const safe override { n.set(n.get() + 1); return n.get(); }
};
struct last final : base {};
struct [[unsafe::send(true), unsafe::sync(true)]] promised { virtual int get() const safe { return 0; } };
struct [[unsafe::sync(true)]] shared { virtual int get() const safe { return 0; } };
struct plain { int n; };

// The type of a value is known.
static_assert(base~is_send && base~is_sync);
static_assert(counter~is_send && !counter~is_sync);

static_assert(!__is_safecxx_send(const base^) && !__is_safecxx_send(base^));
static_assert(!__is_safecxx_sync(const base^));
static_assert(!__is_safecxx_send(const counter^));
static_assert(__is_safecxx_send(const last^) && __is_safecxx_send(last^));
static_assert(__is_safecxx_send(const promised^) && __is_safecxx_send(promised^));
static_assert(__is_safecxx_send(const shared^) && !__is_safecxx_send(shared^));
static_assert(__is_safecxx_send(const plain^) && __is_safecxx_send(plain^));
static_assert(__is_safecxx_send([const base^; 1]) == false);

static_assert(!__has_safecxx_lifetimes(base));
static_assert(__has_safecxx_lifetimes(const int^));
static_assert(!__has_safecxx_lifetimes(int*));

void race(counter c) safe {
  const base^ b = ^const c;
  std2::thread::scope([](const base^ b) safe { b->get(); }, b); // expected-error {{no matching}}
}
