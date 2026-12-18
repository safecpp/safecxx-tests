// In a member function, as in a Rust impl, the class's lifetime parameters
// are the object's: those of the type of an explicit object parameter, those
// the class's template arguments bring into the signature, and those of the
// class-typed parameter of a copy or move constructor or assignment. A call
// binds them to the object's lifetimes. A class's lifetime parameters are
// covariant unless a member uses them invariantly.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T+>
choice opt {
  default none,
  some(T)
};

template<class T+>
struct box1 {
  T v;
  // The parameter's T is the T of self's type.
  void set(self^, T nv) safe { self->v = nv; }
  T get(const self^) safe { return self->v; }
};

struct view/(a) {
  int const^/a p;
  void set(self^, int const^/a np) safe { self->p = np; }
};

template<class T+>
class vec {
  T* unsafe p_;
public:
  // The result's T is the T of self's type.
  T* data(self^) safe { return self->p_; }
  const T* data(const self^) safe { return self->p_; }
  // Incrementing an unsafe-qualified pointer gives one too.
  T^ next(self^) safe { return ^*self->p_++; }
};

void data_of(vec<int^>^ v, vec<int^^>^ w) safe {
  int^* a = mut v.data();
  int^^* b = mut w.data();
}

template<class T>
auto from_raw/(a)(T* p, unsigned long n) -> [T; dyn]^/a {
  return ^*__slice_pointer(p, n);
}

void from_raw_nested(int^^* p) safe {
  unsafe { auto s = from_raw(p, 1); }
}

void set_tmpl(int const^ y) safe {
  box1<int const^> out { y };
  {
    int x = 2;
    mut out.set(^const x); // expected-note {{shared borrow of 'x' created here}}
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  int z = *out.v; // expected-note {{borrow later used here, through 'out'}}
}

void set_named(int const^ y) safe {
  view out { y };
  {
    int x = 2;
    mut out.set(^const x); // expected-note {{shared borrow of 'x' created here}}
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  int z = *out.p; // expected-note {{borrow later used here, through 'out'}}
}

void get_outlives(int const^ y) safe {
  int const^ out = y;
  {
    int x = 2;
    box1<int const^> b { ^const x }; // expected-note {{shared borrow of 'x' created here}}
    out = b.get();
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  int z = *out; // expected-note {{borrow later used here, through 'out'}}
}

void assign_named(int const^ y) safe {
  view out { y };
  {
    int x = 2;
    out = view{ ^const x }; // expected-note {{shared borrow of 'x' created here}}
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  int z = *out.p; // expected-note {{borrow later used here, through 'out'}}
}

void assign_tmpl(int const^ y) safe {
  box1<int const^> out { y };
  {
    int x = 2;
    box1<int const^> in { ^const x }; // expected-note {{shared borrow of 'x' created here}}
    out = rel in;
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  int z = *out.v; // expected-note {{borrow later used here, through 'out'}}
}

void assign_choice(int const^ y) safe {
  opt<int const^> out = .some(y);
  {
    int x = 2;
    out = .some(^const x); // expected-note {{shared borrow of 'x' created here}}
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  opt<int const^> o2 = out; // expected-note {{borrow later used here, through 'out'}}
}

// opt<int const^> is covariant: a longer borrow converts to a shorter one,
// without making the shorter one as long as the longer.
void shorten(int const^ y) safe {
  int x = 1;
  opt<int const^> longer = .some(y);
  opt<int const^> shorter = .some(^const x);
  shorter = longer;
  opt<int const^> use = shorter;
}

// Storing a shorter borrow through a member's mutable borrow is an error.
template<class T+>
struct slot/(a) { T^/a r; };

void store_shorter(slot<int const^> s) safe {
  int x = 1;
  int const^ local = ^const x; // expected-note {{shared borrow of 'x' created here}}
  *s.r = local;
} // expected-error {{'x' goes out of scope while it is still borrowed}}
