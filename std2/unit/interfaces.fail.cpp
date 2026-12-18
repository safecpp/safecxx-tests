// The core interfaces reject what a type can't do: a call through an
// interface the type doesn't implement, a constrained template given such a
// type, a float used where a total order is required, and a container whose
// element type lacks the interface.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct opaque { int v; };

template<std2::ordered T> // expected-note {{because 'impl<opaque, std2::ordered>' evaluated to false}} expected-note {{because 'impl<double, std2::ordered>' evaluated to false}}
bool before(const T^ a, const T^ b) safe { // expected-note 2 {{candidate template ignored}}
  return impl<T, std2::ordered>::lt(a, b);
}

void no_impl(const opaque^ a, const opaque^ b) safe {
  bool x = impl<opaque, std2::equal>::eq(a, b); // expected-error {{'opaque' does not implement interface 'equal'}}
  opaque c = a.std2::cloneable::clone(); // expected-error {{'opaque' does not implement interface 'cloneable'}}
  bool y = before(a, b); // expected-error {{no matching function for call to 'before'}}
}

void no_total_order(double a, double b) safe {
  bool x = before(^const a, ^const b); // expected-error {{no matching function for call to 'before'}}
}

static_assert(impl<std2::vector<opaque>, std2::cloneable>); // expected-error {{static assertion failed}}
static_assert(impl<std2::optional<double>, std2::ordered>); // expected-error {{static assertion failed}}
static_assert(impl<int^, std2::cloneable>); // expected-error {{static assertion failed}}
