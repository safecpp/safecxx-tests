// In a template, a return type that nests a lifetime-carrying class in
// another template's argument list (Opt<View<C>>) has that class's lifetime
// elided like any other: to self's borrow, or to the single parameter
// lifetime. The result therefore keeps the object borrowed.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T> struct Opt { T value; };
template<class C> struct View/(a) { const C^/a p; };

interface Iter {
  typename item_type;
  Opt<item_type> next(self^) safe;
};

template<class C> struct Split/(a) {
  View<C>/a rest;
  Opt<View<C>/a> get(self^) safe { return Opt<View<C>/a>{ self->rest }; }
};

// Through an impl, with the item type an associated type.
template<class C> impl Split<C> : Iter {
  using item_type = View<C>;
  Opt<item_type> next(self^) safe override { return self.get(); }
};

// A free function template, the type written out.
template<class C> Opt<View<C>> next_of(Split<C>^ s) safe { return s.get(); }

// Two levels of nesting, and a borrow of the nested class.
template<class C> Opt<Opt<View<C>>> twice(Split<C>^ s) safe {
  return Opt<Opt<View<C>>>{ s.get() };
}

// A member of a class template whose self is the only lifetime source.
template<class C> struct Holder {
  C value;
  Opt<View<C>> view(const self^) safe {
    return Opt<View<C>>{ View<C>{ ^const self->value } };
  }
};

void ok(Split<int>^ s, Holder<int>^ h) safe {
  auto a = s.Iter::next();
  auto b = next_of(s);
  auto c = twice(s);
  auto d = h.view();
}

// The view borrows from the holder, so the holder can't change while the
// view is in use.
void holder_stays_borrowed() safe {
  Holder<int> h{ 1 };
  Opt<View<int>> v = h.view(); // expected-note {{shared borrow of 'h' created here}}
  mut h.value = 2;             // expected-error {{cannot write to 'h.value' while it is borrowed}}
  int x = *v.value.p;          // expected-note {{borrow later used here}}
}
