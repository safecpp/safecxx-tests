// A safe lambda holds a shared borrow of each variable it captures by
// reference: the closure can't outlive the variable, the variable can't be
// changed while the closure is in use, and the lambda can't change it.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Wno-return-stack-address -Xclang -verify %s

#feature on safety

template<class F> int call(F f) safe { return f(); }

int reads(int x) safe {
  auto f = [&x]() safe { return x; };
  auto g = [&]() safe { return x + f(); };
  int before = call(g);
  x = 2;
  return before + x;
}

int write_while_captured(int x) safe {
  auto f = [&x]() safe { return x; }; // expected-note {{shared borrow of 'x' created here}}
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  return f(); // expected-note {{borrow later used here}}
}

int implicit_capture(int x) safe {
  auto f = [&]() safe { return x; }; // expected-note {{shared borrow of 'x' created here}}
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  return f(); // expected-note {{borrow later used here}}
}

// Neither with nor without a borrow in the signature can the closure leave.
auto escapes(int x) safe {
  return [&x]() safe { return x; }; // expected-error {{cannot infer the lifetime of the return type}}
}

// The body can hand out a borrow of the variable for as long as the closure's
// borrow lasts, not for longer.
void hands_out(int x) safe {
  auto f = [&x]() safe -> const int^/static {
    return ^const x; // expected-error {{lifetime may not live long enough: the lifetime of what the closure captured must outlive /static}}
  };
}

void writes(int x) safe {
  auto f = [&x]() safe { x = 2; }; // expected-error {{cannot write to 'x': it is reached through a shared borrow}} expected-note {{capture a mutable borrow, as in '[p = ^x]'}}
}
void writes_mutable(int x) safe {
  auto g = [&x]() mutable safe { ++x; }; // expected-error {{cannot write to 'x': it is reached through a shared borrow}} expected-note {{capture a mutable borrow}}
}
void borrows_mutably(int x) safe {
  auto h = [&]() safe { int^ p = mut x; *p = 2; }; // expected-error {{cannot mutably borrow 'x': it is reached through a shared borrow}} expected-note {{capture a mutable borrow}}
}

int through_a_mutable_borrow(int x) safe {
  auto f = [p = ^x]() mutable safe { *p = 2; };
  mut f();
  return x;
}

// A lambda that isn't safe can only be called where the caller answers for
// it, so its captures are plain references.
int unsafe_lambda(int x) safe {
  auto f = [&x]() { x = 2; };
  x = 3;
  unsafe { f(); }
  return x;
}
