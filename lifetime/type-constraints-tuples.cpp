// A type-parameter constraint ('T : static', 'Ts... : static') applies to
// the lifetimes its argument brings wherever the parameter appears, also
// inside a tuple that names other template parameters or a pack, ((U, T)
// and (F, (Args...,))). std2::thread's entry point takes a pointer to such
// a tuple.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void reader(const int^/static p) safe { }

template<class T>
void one/(where T: static)((int, T)* p) safe {
  unsafe { (int, T) x = *p; }
  reader(x.1);
}

template<class U, class T>
void two/(where T: static)((U, T)* p) safe {
  unsafe { (U, T) x = *p; }
  reader(x.1);
}

template<class U, class T>
void by_value/(where U: static, T: static)((U, T) p) safe {
  reader(p.1);
}

template<class F, class... Args>
void nested/(where F: static, Args...: static)((F, (Args...,))* p) safe {
  unsafe { (F, (Args...,)) x = *p; }
  reader(x.1.0);
  reader(x.1.1);
}

// Without the constraint the lifetime is the function's own, which a
// /static parameter does not accept.
template<class U, class T>
void unconstrained((U, T) p) safe {
  reader(p.1); // expected-error {{lifetime may not live long enough: the lifetime of 'p' must outlive /static}}
}

using fn = void(*)(const int^/static) safe;

void use(const int^/static p) safe {
  unsafe { (int, const int^/static) a = (1, p); one(&a); }
  unsafe { (bool, const int^/static) b = (true, p); two(&b); }
  by_value((1, p));
  unsafe {
    (fn, (const int^/static, const int^/static)) c = (reader, (p, p));
    nested(&c);
  }
  unconstrained((1, p)); // expected-note {{in instantiation of function template specialization}}
}

// The constraint is checked at the call: a borrow of a local doesn't
// outlive /static.
void local() safe {
  int x = 1;
  by_value((1, ^const x)); // expected-note {{shared borrow of 'x' created here}}
} // expected-error {{'x' goes out of scope while it is still borrowed}}
