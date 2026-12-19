// C++26 pack indexing and structured binding packs used with the dialect's
// borrows, tuples and member packs: they compose, and what they produce is
// still borrow-checked. (Expansion statements are in
// safe-context/expansion-statement.cpp.)
// REQUIRES: safecxx
// RUN: %safecxx -std=c++26 -fsyntax-only -Xclang -verify %s

#feature on safety

struct P { int a; int b; int c; };

// Pack indexing, of types and of expressions.
template <class... Ts> Ts...[0] first(Ts... ts) safe { return ts...[0]; } // expected-note {{candidate template ignored: substitution failure [with Ts = <const int ^/a, const int ^/a>]: cannot infer the lifetime of the return type}}
template <class... Ts> auto last(Ts... ts) safe { return ts...[sizeof...(Ts) - 1]; }

template <class... Ts> struct Holder {
  Ts... m; // the dialect's member pack
  using First = Ts...[0];
};

int pack_indexing() safe {
  Holder<int, char>::First v = first(1, 'c');
  (int, char, long) t = (1, 'c', 2L);
  return v + last(1, 2, 3) + t.0;
}

// A borrow taken out of a pack by index is a borrow like any other.
int indexed_borrow_checked() safe {
  int a = 1;
  const int^ r = last(0, ^const a); // expected-note {{shared borrow of 'a' created here}}
  a = 2; // expected-error {{cannot write to 'a' while it is borrowed}}
  return *r; // expected-note {{borrow later used here, through 'r'}}
}

// Structured binding packs, over a class and over a tuple.
template <class T> int sum(T t) safe {
  auto [...xs] = t;
  return (xs + ...);
}

int binding_packs() safe {
  P p{1, 2, 3};
  (int, int) t = (4, 5);
  return sum(p) + sum(t);
}

// A pack-indexed return type does not carry a lifetime from the parameter
// it names, so it can't be a borrow when the pack has several: the call is
// rejected, not accepted unchecked.
auto indexed_return/(a)(const int^/a x, const int^/a y) safe -> const int^/a {
  return first(x, y); // expected-error {{no matching function for call to 'first'}}
}
