// An interface can constrain a template parameter pack: 'template<I... Ts>'
// requires every type of the pack to implement I.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

interface named { int id(const self^) safe; };
struct A {};
struct B {};
struct C {};
impl A : named { int id(const self^) safe override { return 1; } };
impl B : named { int id(const self^) safe override { return 2; } };

template<named... Ts> // expected-note 2 {{because 'impl<C, named>' evaluated to false}}
int total(const Ts^... xs) safe { // expected-note 2 {{candidate template ignored: constraints not satisfied}}
  return (0 + ... + xs.named::id());
}

template<named... Ts> struct all_named {}; // expected-note {{because 'impl<C, named>' evaluated to false}}
template<class... Ts> struct holder {};
template<named... Ts> impl holder<Ts...> : named {
  int id(const self^) safe override { return static_cast<int>(sizeof...(Ts)); }
};

int use(const A^ a, const B^ b, const C^ c) safe {
  int n = total(a, b) + total(a) + total();
  n += total(a, c); // expected-error {{no matching function for call to 'total'}}
  n += total(c);    // expected-error {{no matching function for call to 'total'}}
  return n;
}

static_assert(impl<holder<>, named>);
static_assert(impl<holder<A, B>, named>);
static_assert(!impl<holder<A, C>, named>);
all_named<A, B> ok;
all_named<A, C> bad; // expected-error {{constraints not satisfied for class template 'all_named'}}
