// The body of a function relies on the bounds the types in its signature
// imply: what a borrow refers to outlives it, and a class's where-clause. Every
// call has to meet them, also one through a pointer.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct Foo/(a, b where b : a) {
  const int^/a x;
  const int^/b y;
  auto g(const self^, const int^/b p) safe -> const int^/a { return p; }
  static auto st(const Foo^ o, const int^/b p) safe -> const int^/a { return p; }
  static auto shorten(const int^/b p) safe -> const int^/a { return p; }
};
auto h/(a, b)(const Foo/a/b^ o, const int^/b p) safe -> const int^/a { return p; }
auto n/(a, b)(const int^ const/b ^/a q, const int^/b p) safe -> const int^/a { return p; }

// /s does not outlive /l, so each of these would return a borrow that is too
// short.
auto t1/(s, l)(const Foo/l/l^ o, const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  return o->g(p); // expected-error {{lifetime may not live long enough}}
}
auto t2/(s, l)(const Foo/l/l^ o, const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  return (&Foo::g)(o, p); // expected-error {{lifetime may not live long enough}}
}
auto t3/(s, l)(const Foo/l/l^ o, const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  return Foo::st(o, p); // expected-error {{lifetime may not live long enough}}
}
auto t5/(s, l)(const Foo/l/l^ o, const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  return h(o, p); // expected-error {{lifetime may not live long enough}}
}
auto t6/(s, l)(const Foo/l/l^ o, const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  auto f = &h;
  return f(o, p); // expected-error {{lifetime may not live long enough}}
}
auto t7/(s, l)(const int^ const/l ^/l q, const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  return n(q, p); // expected-error {{lifetime may not live long enough}}
}
auto t8/(s, l)(const int^ const/l ^/l q, const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  auto f = &n;
  return f(q, p); // expected-error {{lifetime may not live long enough}}
}

// The same calls with lifetimes that meet the bounds.
auto ok1/(l)(const Foo/l/l^ o, const int^/l p) safe -> const int^/l { return h(o, p); }
auto ok2/(l)(const int^ const/l ^/l q, const int^/l p) safe -> const int^/l { return n(q, p); }
auto ok3/(s, l where s : l)(const Foo/l/l^ o, const int^/s p) safe -> const int^/l {
  auto f = &h;
  return f(o, p);
}

// The type of a pointer to a member function doesn't say what the class
// requires, or that its lifetimes are the object's, so taking one is unsafe.
void pointers() safe {
  auto f = &Foo::shorten; // expected-error {{naming, other than to call it, a member function whose signature uses the lifetimes of its class, which a function pointer does not keep track of, is unsafe in a safe context}} expected-note {{'unsafe' block}}
  auto g = Foo::shorten;  // expected-error {{uses the lifetimes of its class}} expected-note {{'unsafe' block}}
  unsafe { auto k = &Foo::shorten; }
}
void through_object(const Foo^ o) safe {
  auto f = o->shorten; // expected-error {{uses the lifetimes of its class}} expected-note {{'unsafe' block}}
  int x = 1;
  o->shorten(^const x);
}
struct Get/(a) {
  const int^/a x;
  auto get(const self^) safe -> const int^/a { return self.x; }
  int value(const self^) safe { return *self.x; }
};
auto forever(const Get^ o) safe -> const int^/static {
  auto f = &Get::get; // expected-error {{uses the lifetimes of its class}} expected-note {{'unsafe' block}}
  return f(o);
}
// A lambda that makes the call keeps them, and a signature that doesn't name
// them has nothing to lose.
int instead(const Get^ o) safe {
  auto f = [](const Get^ p) safe -> int { return *p->get(); };
  auto g = &Get::value;
  return f(o) + g(o);
}

// Without a where-clause there is nothing to lose.
struct Plain/(a) {
  const int^/a x;
  static auto same(const int^/a p) safe -> const int^/a { return p; }
};
int plain(const int^ p) safe {
  auto f = &Plain::same;
  return *f(p);
}
