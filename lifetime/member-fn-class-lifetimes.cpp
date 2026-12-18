// Member functions name the lifetime parameters of their class, as the
// functions of `impl<'a> View<'a>` do in Rust: instance and static members,
// constructors, definitions out of the class, and members with lifetime
// parameters of their own.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct view/(a) {
  const int^/a p;

  view(const int^/a q) safe : p(q) {}

  // fn get(&self) -> &'a i32
  auto get(const self^) safe -> const int^/a;

  // fn set(&mut self, q: &'a i32)
  void set(self^, const int^/a q) safe { self->p = q; }

  // fn pick<'b>(&'b self, o: &'b i32) -> &'b i32
  auto pick/(b)(const self^/b, const int^/b o) safe -> const int^/b {
    return o;
  }

  // fn dup(&self) -> View<'a>
  view/a dup(const self^) safe { return view(self->p); }

  // fn make(q: &'a i32) -> View<'a>
  static view/a make(const int^/a q) safe { return view(q); }

  // fn bad(q: &i32) -> View<'a>: q's lifetime is unrelated to 'a.
  static view/a bad(const int^ q) safe {
    return view(q); // expected-error {{lifetime may not live long enough}}
  }
};

auto view::get(const self^) safe -> const int^/a { return self->p; }

template<class T>
struct tview/(a) {
  const T^/a p;
  auto get(const self^) safe -> const T^/a { return self->p; }
};

const int^ from_get(view v) safe { return v.get(); }
const int^ from_template(tview<int> v) safe { return v.get(); }

void set_escape(view^ v) safe {
  int x = 1;
  mut v->set(^const x); // expected-note {{shared borrow of 'x' created here}}
} // expected-error {{'x' goes out of scope while it is still borrowed}}

void set_unrelated(view^ v, const int^ y) safe {
  mut v->set(y); // expected-error {{lifetime may not live long enough}}
}

void dup_escape(view^ out) safe {
  int x = 1;
  view v(^const x); // expected-note {{shared borrow of 'x' created here}}
  *out = v.dup();
} // expected-error {{'x' goes out of scope while it is still borrowed}}

void make_escape(view^ out) safe {
  int x = 1;
  *out = view::make(^const x); // expected-note {{shared borrow of 'x' created here}}
} // expected-error {{'x' goes out of scope while it is still borrowed}}

void ctor_escape(view^ out) safe {
  int x = 1;
  *out = view(^const x); // expected-note {{shared borrow of 'x' created here}}
} // expected-error {{'x' goes out of scope while it is still borrowed}}

int use() safe {
  int x = 1;
  view v(^const x);
  const int^ r = v.get();
  view w = view::make(^const x);
  view d = w.dup();
  tview<int> t { ^const x };
  return *r + *d.get() + *t.get() + *v.pick(^const x);
}
