// Outlives-relations between a class's lifetime parameters, as in Rust: the
// ones it declares ('/(a, b where b : a)', '/(a where T : a)') and the ones
// its members need (a member 'const T^/a p' makes T's lifetimes outlive 'a').
// A function may assume them for the types of its signature (implied
// bounds); every object of the type must meet them.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T>
struct ref/(a) { const T^/a p; };

// fn get<'a, 'b>(r: Ref<'a, &'b i32>) -> &'a i32 { *r.p }: 'b: 'a is implied.
auto get/(a, b)(ref<const int^/b>/a r) safe -> const int^/a { return *r.p; }

// struct Two<'a, 'b: 'a> { x: &'a i32, y: &'b i32 }
struct two/(a, b where b : a) {
  const int^/a x;
  const int^/b y;
};

// 'b : a' comes from the class's declared constraint.
auto shorter/(a, b)(two/a/b t) safe -> const int^/a { return t.y; }

// Without it, the same function is an error.
struct loose/(a, b) {
  const int^/a x;
  const int^/b y;
};
auto loose_shorter/(a, b)(loose/a/b t) safe -> const int^/a {
  return t.y; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
} // expected-note@-2 {{declare it with the outlives-constraint 'b : a'}}

// A declared constraint on a type parameter.
template<class T>
struct holder/(a where T : a) { T value; const int^/a tag; };
auto inner/(a, b)(holder<const int^/b>/a h) safe -> const int^/a {
  return h.value;
}

// Through a member of a class type: wrap's member relates its lifetimes as
// ref's do.
template<class T>
struct wrap/(a) { ref<T>/a r; };
auto unwrap/(a, b)(wrap<const int^/b>/a w) safe -> const int^/a {
  return *w.r.p;
}

// An object of the type must meet the relations: building a two whose 'b'
// ends first would let shorter() return the short borrow as the long one.
int make_bad() safe {
  int long_lived = 1;
  const int^ keep = ^const long_lived;
  {
    int short_lived = 2;
    two t { ^const long_lived, ^const short_lived }; // expected-note {{shared borrow of 'short_lived' created here}}
    keep = shorter(t);
  } // expected-error {{'short_lived' goes out of scope while it is still borrowed}}
  return *keep; // expected-note {{borrow later used here, through 'keep'}}
}

int make_ok() safe {
  int long_lived = 1;
  int also_long = 2;
  const int^ keep = ^const long_lived;
  {
    two t { ^const long_lived, ^const also_long };
    keep = shorter(t);
  }
  return *keep;
}
