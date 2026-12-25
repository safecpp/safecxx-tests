// What is reached through a shared borrow can stay borrowed for as long as
// that borrow lasts, even when the borrow is itself held in something that
// lasts less. Through a mutable borrow it can't. As in Rust.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note %s

#feature on safety

struct Shared/(a) { const int^/a p; };
struct Mutable/(a) { int^/a p; };

auto shared/(a)(const Shared/a^ s) safe -> const int^/a {
  return ^const *s->p;
}
auto shared_in_mutable/(a)(Shared/a^ s) safe -> const int^/a {
  return ^const *s->p;
}
auto mutable_in_shared/(a)(const Mutable/a^ m) safe -> const int^/a {
  return ^const *m->p; // expected-error {{lifetime may not live long enough}}
}
auto mutable_in_mutable/(a)(Mutable/a^ m) safe -> int^/a {
  return ^*m->p; // expected-error {{lifetime may not live long enough}}
}

void use(int) safe;

void holder_changes(int x, int y) safe {
  Shared s{^const x};
  const int^ r = ^const *s.p;
  s.p = ^const y;
  use(*r);
}

void still_borrowed(int x) safe {
  Shared s{^const x};
  const int^ r = ^const *s.p;
  x = 1; // expected-error {{cannot write to 'x' while it is borrowed}}
  use(*r);
}

const int^ outlives_holder(const int^ x) safe {
  Shared s{x};
  return ^const *s.p;
}
