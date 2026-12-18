// Free regions: a function body may only relate the lifetimes of its
// signature as its lifetime parameters' outlives-constraints allow.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// The draft's get_x and get_y: returning the borrow with the lifetime the
// result names is fine.
auto get_x/(a, b)(const int^/a x, const int^/b y) -> const int^/a {
  return x;
}

// Returning y as /a needs /b : /a, which isn't declared.
auto get_wrong/(a, b)(const int^/a x, const int^/b y) -> const int^/a { // expected-note {{declare it with the outlives-constraint 'b : a' in the function's lifetime parameters}}
  return y; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}

// With the constraint declared, it is.
auto get_declared/(a, b where b : a)(const int^/a x, const int^/b y)
    -> const int^/a {
  return y;
}

// Constraints are transitive.
auto get_transitive/(a, b, c where c : b, b : a)(const int^/a x,
                                                 const int^/c z)
    -> const int^/a {
  return z;
}

// /static outlives everything; nothing else outlives /static.
auto to_static/(a)(const int^/a x) -> const int^/static { // expected-note {{declare it with the outlives-constraint 'a : static' in the function's lifetime parameters}}
  return x; // expected-error {{lifetime may not live long enough: /a must outlive /static}}
}

auto from_static/(a)(const int^/static s, const int^/a x) -> const int^/a {
  return s;
}

auto declared_static/(a where a : static)(const int^/a x)
    -> const int^/static {
  return x;
}

// Elided lifetimes: the single parameter's lifetime is the result's.
const int^ elided(const int^ p) {
  return p;
}

// Choosing between two borrows needs both to outlive the result.
auto pick/(a, b)(bool c, const int^/a x, const int^/b y) -> const int^/a {
  if (c)
    return x;
  return y; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}           // expected-note@-4 {{declare it with the outlives-constraint 'b : a'}}

// Mutable borrows are invariant in their pointee: storing a borrow through
// one needs the lifetimes to match both ways.
void store/(a, b)(const int^/a^ slot, const int^/b value) { // expected-note {{declare it with the outlives-constraint 'b : a'}}
  *slot = value; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}

void store_declared/(a, b where b : a)(const int^/a^ slot,
                                       const int^/b value) {
  *slot = value;
}

// A borrow of a local can't be returned: the local goes out of scope while
// the result still refers to it.
const int^ local(const int^ p) {
  int x = 1;
  // The return leaves x's scope with the loan still in scope.
  return ^const x; // expected-note {{shared borrow of 'x' created here}} \
                   // expected-error {{'x' goes out of scope while it is still borrowed}} \
                   // expected-warning {{address of stack memory associated with local variable 'x' returned}}
}

// Class lifetime parameters are universal in member functions.
class view/(a) {
public:
  const int^/a p;

  const int^/a get() const {
    return p;
  }

  void set(const int^ q) {
    p = q; // expected-error {{lifetime may not live long enough: the lifetime of 'q' must outlive /a}}
  }
};

// Only the relation the body needs is reported, not what follows from it:
// storing value needs /b : /a, and slot's type implies /a : (slot's own
// lifetime), so /b : (slot's own lifetime) would follow.
//
// Lifetimes declared equal (a : c and c : a) are both reported when neither
// is known to be outlived.
// expected-note@+2 {{declare it with the outlives-constraint 'a : b'}}
// expected-note@+1 {{declare it with the outlives-constraint 'c : b'}}
auto equal_lifetimes/(a, b, c where a : c, c : a)(const int^/a x,
                                                 const int^/b y,
                                                 const int^/c z)
    -> const int^/b {
  return x;  // expected-error {{lifetime may not live long enough: /a must outlive /b}} \
             // expected-error {{lifetime may not live long enough: /c must outlive /b}}
}
