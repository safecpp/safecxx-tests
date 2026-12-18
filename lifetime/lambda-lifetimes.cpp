// Lambdas and the lifetimes around them, as Rust closures:
//  - a lambda names the lifetime parameters of the function it is in, in its
//    signature and body, with that function's constraints between them;
//  - a closure whose captures hold lifetimes has a lifetime parameter of its
//    own, which a lifetime of its captures or of its deduced result that
//    nothing names is; building it borrows what it captures, and returning or
//    keeping it keeps those borrows.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// let g = |y: &'a i32| -> &'a i32 { y };
auto name_outer/(a)(const int^/a x) safe -> const int^/a {
  auto g = [](const int^/a y) safe -> const int^/a { return y; };
  return g(x);
}

// let g = || x;
auto capture/(a)(const int^/a x) safe -> const int^/a {
  auto g = [x]() safe { return x; };
  return g();
}

auto pass_short/(a)(const int^/a x) safe -> const int^/a {
  auto g = [](const int^/a y) safe -> const int^/a { return y; };
  int local = 1;
  return g(^const local); // expected-note {{shared borrow of 'local' created here}}
  // expected-error@-1 {{'local' goes out of scope while it is still borrowed}}
}

auto body_unrelated/(a)(const int^/a x) safe -> const int^/a {
  auto g = [](const int^ y) safe -> const int^/a {
    return y; // expected-error {{lifetime may not live long enough: the lifetime of 'y' must outlive /a}}
  };
  return g(x);
}

// The enclosing function's 'b : a' holds in the lambda.
auto outer_constraint/(a, b where b : a)(const int^/a x, const int^/b y) safe
    -> const int^/a {
  auto g = [](const int^/b z) safe -> const int^/a { return z; };
  return g(y);
}

int capture_escape() safe {
  int other = 0;
  const int^ keep = ^const other;
  {
    int y = 1;
    const int^ py = ^const y; // expected-note {{shared borrow of 'y' created here}}
    auto g = [py]() safe { return py; };
    keep = g();
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *keep; // expected-note {{borrow later used here, through 'keep'}}
}

// fn make<'a>(x: &'a i32) -> impl Fn() -> i32 + 'a
auto make/(a)(const int^/a x) safe {
  return [x]() safe { return *x; };
}

auto leak/(a)(const int^/a x) safe {
  auto mk = [](const int^ q) safe { return [q]() safe { return *q; }; };
  int y = 2;
  return mk(^const y); // expected-note {{shared borrow of 'y' created here}}
  // expected-error@-1 {{'y' goes out of scope while it is still borrowed}}
}

auto pass/(a)(const int^/a x) safe {
  auto mk = [](const int^ q) safe { return [q]() safe { return *q; }; };
  return mk(x);
}

// A lambda in the signature of another lambda: the outer one has no type
// while the inner one is checked.
int nested_signature() safe {
  auto f = [](decltype([]() safe { return 1; }) g) safe { return g(); };
  return 0;
}

int use() safe {
  int y = 2;
  auto g = make(^const y);
  auto h = pass(^const y);
  return g() + h();
}
