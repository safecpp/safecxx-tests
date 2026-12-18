// Lifetime elision for a return type whose lifetimes come from a template's
// arguments. A class nested in a class template, named from inside that
// template, has the template's lifetimes as its own; a return type built from
// it (opt<ref>) elides them from self, as a return type naming ref directly
// does. Lifetimes of a type substituted for a template parameter of the
// function's own signature are still shared with that parameter. A choice's
// storage union passes the choice's lifetimes through to the payloads, so a
// binding of a borrow payload carries the operand's lifetime.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T+>
choice opt {
  default none,
  some(T)
};

struct counter { int n; };

template<class T+>
class cellish {
  T* unsafe t_;
  counter count_;
public:
  cellish(T* t) noexcept safe : t_(t), count_{0} { }

  class ref/(a) {
    T* value_;
    counter const^/a c_;
  public:
    ref(T* value, counter const^/a c) noexcept safe : value_(value), c_(c) { }
    ~ref() safe { }
  };

  ref get1(self const^) noexcept safe {
    unsafe { return ref{self->t_, self->count_}; }
  }

  opt<ref> get2(self const^) noexcept safe {
    unsafe { return .some(ref{self->t_, self->count_}); }
  }

  ref get3(self const^) noexcept safe {
    auto o = self.get2();
    return match(rel o) {
      .some(b) => rel b;
      .none => self.get1();
    };
  }

  opt<ref> get4(self const^) noexcept safe {
    auto o = self.get2();
    return rel o;
  }

  void bump(self^) noexcept safe { ++self->count_.n; }
};

void use(cellish<int> const^ c) safe {
  auto r2 = c.get2();
  auto r3 = c.get3();
  auto r4 = c.get4();
}

void mutate_while_borrowed(cellish<int>^ c) safe {
  auto r = c.get2(); // expected-note {{shared borrow of '*c' created here}}
  c.bump(); // expected-error {{cannot mutably borrow '*c' while it is borrowed}}
  auto keep = rel r; // expected-note {{borrow later used here, through 'r'}}
}

template<typename T>
opt<T> wrap(T t) safe { return .some(t); }

void wrap_outlives(int const^ y) safe {
  opt<int const^> out = .some(y);
  {
    int x = 2;
    out = wrap(^const x); // expected-note {{shared borrow of 'x' created here}}
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  match(out) { // expected-note {{borrow later used here, through 'out'}}
    .some(r) => (void)*r;
    .none => (void)0;
  };
}

template<typename T>
auto payload/(a)(opt<T const^/a> o, T const^/a fallback) safe -> T const^/a {
  return match(o) {
    .some(r) => r;
    .none => fallback;
  };
}

void payload_lives(int const^ y) safe {
  int x = 2;
  opt<int const^> o = .some(^const x);
  int z = *payload(o, y);
}

void payload_outlives(int const^ y) safe {
  int const^ out = y;
  {
    int x = 2;
    opt<int const^> o = .some(^const x); // expected-note {{shared borrow of 'x' created here}}
    out = payload(o, y);
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  int z = *out; // expected-note {{borrow later used here, through 'out'}}
}
