// A mutable borrow is unique, so a class that holds one, and a choice with
// one as a payload, has no implicit copy or move: either would leave two
// usable mutable borrows of one object. Its objects are relocated.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>
#include <utility>

struct H/(a) { // expected-note {{candidate function (the implicit copy assignment operator) has been implicitly deleted}}
  std2::vector<int>^/a v; // expected-note 3 {{copy constructor of 'H' is implicitly deleted because field 'v' is of mutable borrow type}}
};

// With a copy, an element borrow taken through one object would dangle
// after a push through the other.
int copied() safe {
  std2::vector<int> vec { };
  mut vec.push_back(1);
  H h{^vec};
  H g = cpy h; // expected-error {{call to implicitly-deleted copy constructor of 'H'}}
  return 0;
}

// A move constructor does not end its source.
int moved() safe {
  std2::vector<int> vec { };
  H h{^vec};
  H g = std::move(h); // expected-error {{call to implicitly-deleted copy constructor of 'H'}}
  return 0;
}

int assigned() safe {
  std2::vector<int> vec { };
  std2::vector<int> other { };
  H h{^vec};
  H g{^other};
  mut g.operator=(h); // expected-error {{call to deleted member function 'operator='}}
  return 0;
}

struct Outer/(a) {
  H/a inner; // expected-note {{copy constructor of 'Outer' is implicitly deleted because field 'inner' has a deleted copy constructor}}
  int n;
};

int nested() safe {
  std2::vector<int> vec { };
  Outer o{H{^vec}, 1};
  Outer p = cpy o; // expected-error {{call to implicitly-deleted copy constructor of 'Outer'}}
  return 0;
}

choice C/(a) {
  none,
  some(int^/a), // expected-note {{copy constructor of 'C' is implicitly deleted because field 'some' is of mutable borrow type}}
};

int choice_copied() safe {
  int x = 1;
  C c = .some(^x);
  C d = cpy c; // expected-error {{call to implicitly-deleted copy constructor of 'C'}}
  return 0;
}

// A shared borrow can be copied, so a class that holds only shared borrows
// keeps its copy.
struct View/(a) {
  const int^/a p;
};

int shared_copied() safe {
  int x = 1;
  View v{^const x};
  View w = cpy v;
  return *v.p + *w.p;
}

// Relocation, construction, passing and returning need neither a copy nor
// a move.
auto make/(a)(std2::vector<int>^/a v) safe -> H/a {
  H h{v};
  return h;
}

auto pass/(a)(H/a h) safe -> H/a {
  H g = rel h;
  return g;
}

int relocated() safe {
  std2::vector<int> vec { };
  mut vec.push_back(1);
  H h = make(^vec);
  H g = pass(rel h);
  mut g.v->push_back(2);
  return 0;
}
