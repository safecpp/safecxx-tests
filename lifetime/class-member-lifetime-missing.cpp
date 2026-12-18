// Every lifetime a non-static data member or choice payload holds must be
// named, as in Rust ("missing lifetime specifier"): a lifetime parameter of
// the class, or '/static'. Otherwise a borrow could escape into the object
// without the borrow checker seeing it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<typename T> struct Box { T value; };
class view/(a) { const int^/a p; };

struct plain_borrow {
  const int^ p; // expected-error {{member 'p' of type 'const int ^' holds a lifetime that is not named}} expected-note {{consider introducing a named lifetime parameter 'a'}}
};

struct placeholder {
  const int^/_ p; // expected-error {{member 'p' of type 'const int ^/_' (aka 'const int ^') holds a lifetime that is not named}}
};

struct static_borrow {
  const int^/static p;
};

struct named/(a) {
  const int^/a p;
  const int^ q; // expected-error {{member 'q' of type 'const int ^' holds a lifetime that is not named}}
};

struct holds_view {
  view v; // expected-error {{member 'v' of type 'view' holds a lifetime that is not named}} expected-note {{consider introducing a named lifetime parameter 'a'}}
};

struct holds_view_named/(a) {
  view/a v;
};

struct holds_static_view {
  view/static v;
};

struct box_of_borrow {
  Box<const int^> b; // expected-error {{member 'b' of type 'Box<const int ^>' holds a lifetime that is not named}} expected-note {{consider introducing a named lifetime parameter 'a'}}
};

struct box_of_borrow_named/(a) {
  Box<const int^/a> b;
};

// Lifetimes inside a function type are the function's own.
struct no_lifetimes {
  Box<int> b;
  void (*fp)(const int^);
};

choice iopt {
  some(const int^), // expected-error {{alternative 'some' of type 'const int ^' holds a lifetime that is not named}}
  none
};

choice iopt_named/(a) {
  some(const int^/a),
  none
};

// A class template's pattern is checked; a type parameter's lifetimes are
// the specialization's invented parameters.
template<typename T> struct holds_borrow_of_t {
  const T^ p; // expected-error {{member 'p' of type 'const T ^' holds a lifetime that is not named}} expected-note {{consider introducing a named lifetime parameter 'a'}}
};

template<typename T> struct holds_t {
  T x;
};
void takes_holds_t(holds_t<const int^> h);
