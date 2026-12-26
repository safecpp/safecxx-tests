// 'this' is a pointer. In a safe member function it acts as a borrow of the
// object whose lifetime nothing names, so a borrow through it can't be
// returned or kept. In a lambda that captured it, using it is unsafe.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct counter {
  int n = 0;

  int get() const safe { return n; }
  int local() const safe { const int^ p = ^n; return *p; }
  void add() safe { int^ p = mut n; *p += 1; }

  const int^/static leaks() const safe { return ^n; } // expected-error {{the lifetime of '*this' must outlive /static}}
  const int^/static leaks_arrow() const safe { return ^this->n; } // expected-error {{the lifetime of '*this' must outlive /static}}
  int^/static leaks_mut() safe { return mut n; } // expected-error {{the lifetime of '*this' must outlive /static}}
  auto leaks_param/(a)(const int^/a p) const safe -> const int^/a { return ^n; } // expected-error {{the lifetime of '*this' must outlive /a}}

  auto captures() const safe {
    return [this]() safe { return n; }; // expected-error {{using the 'this' that a lambda captured}} expected-note {{unsafe}}
  }
  auto captures_all() const safe {
    return [&]() safe { return get(); }; // expected-error {{using the 'this' that a lambda captured}} expected-note {{unsafe}}
  }
  auto captures_copy() const safe {
    return [*this]() safe { return n; }; // expected-error {{using the 'this' that a lambda captured}} expected-note {{unsafe}}
  }
  auto answers_for_it() const safe {
    return [this]() safe { unsafe { return n; } };
  }
  auto by_borrow(self const^) safe {
    return [self]() safe { return self->n; };
  }
  int nested() const safe {
    auto f = [this]() safe {
      auto g = [this]() safe { unsafe { return n; } };
      return g();
    };
    return f();
  }
};

template<class T>
struct cell/(a) {
  const T^/a p;
  cell(const T^/a p) safe : p(p) {}
  // What the object holds may outlive it.
  const T^/a get() const safe { return p; }
};

auto passes/(a)(const int^/a x) safe -> const int^/a {
  cell<int> c(x);
  return c.get();
}

int dangles() safe {
  counter c;
  return c.get();
}
