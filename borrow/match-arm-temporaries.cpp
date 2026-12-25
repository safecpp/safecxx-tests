// A match arm that yields a borrow of its own temporary dangles: the
// temporary ends with the arm. The same goes for the value of the match, if
// its destructor would look at the temporary.
// REQUIRES: safecxx-borrowck, safecxx-choice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct temp {
  int v;
  explicit temp(int v) safe : v(v) {}
  ~temp() safe;
  const int^ get(const self^) safe { return ^self->v; }
  int value(const self^) safe { return self->v; }
};

struct pod { int v; ~pod() safe; };

struct holder/(a) {
  const int^/a r;
  holder(const int^/a r) safe : r(r) {}
  ~holder() safe;
  int value(const self^) safe { return *self->r; }
  int count = 0;
};

int read(const int^ x) safe;

int borrow_of_arm(int c, const int^ other) safe {
  return read(match(c) { 0 => temp(3).get(); _ => other; }); // expected-error {{cannot drop a temporary while it is borrowed}} expected-note 2 {{}}
}

int borrow_in_value(int c, const int^ other) safe {
  return match(c) { 0 => holder(temp(3).get()); _ => holder(other); }.value(); // expected-error {{cannot drop a temporary while it is borrowed}} expected-note 2 {{}}
}

int borrow_in_destructor(int c, const int^ other) safe {
  return match(c) { 0 => holder(temp(3).get()); _ => holder(other); }.count; // expected-error {{cannot drop a temporary while it is borrowed}} expected-note 2 {{}}
}

int borrow_of_nested_operand(int c, const int^ other) safe {
  return read(match(c) { 0 => match(pod{3}) { [^v] => ^const *v; }; _ => other; }); // expected-error {{cannot drop a temporary while it is mutably borrowed}} expected-note 2 {{}}
}


int copied(int c, const int^ other) safe {
  return match(c) { 0 => *temp(3).get(); _ => *other; };
}

int borrow_of_other(int c, const temp^ t) safe {
  return read(match(c) { x if (*temp(x).get() == 3) => t->get(); _ => ^t->v; });
}

int borrow_of_operand() safe {
  return read(match(pod{3}) { [^v] => ^const *v; });
}

int value(int c, const int^ other) safe {
  return match(c) { 0 => holder(other); _ => holder(other); }.value();
}

