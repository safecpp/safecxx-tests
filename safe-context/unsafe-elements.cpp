// A container destroys its elements, so destroying it is unsafe when their
// destructor is not safe, and so is a by-value parameter of such a type.
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety
#include <std2.h>
#include <std2/sync.h>
#include <string>

struct M { int n = 0; M() safe; ~M(); }; // expected-note 1+ {{'~M' is declared here without 'safe'}}
struct Ok { int n = 0; ~Ok() safe { } };

void vector() safe {
  std2::vector<M> v{}; // expected-error {{destroying 'std2::vector<M>' is unsafe in a safe context, because it calls '~M', which is not 'safe'}} \
                       // expected-note {{'unsafe' block}} expected-note {{qualify the element type 'unsafe' to take responsibility for destroying 'M'}}
}

// Every owner in std2, and owners inside others.
void owners(
  std2::box<M> a,                    // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::rc<M> b,                     // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::arc<M> c,                    // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::deque<M> d,                  // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::map<int, M> e,               // expected-error {{it calls '~M'}}
  std2::unordered_map<int, M> f,     // expected-error {{it calls '~M'}}
  std2::vector<std2::box<M>> g,      // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::optional<std2::vector<M>> h, // expected-error {{destroying 'std2::optional<std2::vector<M>>' is unsafe in a safe context, because it calls '~M'}} expected-note {{qualify}}
  std2::into_iterator<M> i,          // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::sender<M> j,                 // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::receiver<M> k,               // expected-error {{it calls '~M'}} expected-note {{qualify}}
  std2::box<[M; 2]> l,               // expected-error {{it calls '~M'}}
  std2::vector<(int, M)> m           // expected-error {{it calls '~M'}}
) safe { }

// The destructor of a standard library class is not safe.
void legacy(std2::box<std::string> v) safe { } // expected-error {{which is not 'safe'}} expected-note {{qualify the element type 'unsafe'}}

// By-value parameters, which the function destroys, and so 'drp' of one.
struct Has { M m; };
void param(M m) safe { }         // expected-error {{calling destructor '~M', which is not 'safe', is unsafe in a safe context}}
void member(Has h) safe { }      // expected-error {{destroying 'Has' is unsafe in a safe context, because it calls '~M'}}
void dropped(M m) safe { drp m; } // expected-error {{calling destructor '~M'}}
void local() safe {
  M m; // expected-error {{calling destructor '~M'}} expected-note {{'unsafe' block}}
  drp m;
}

// A parameter whose type is a template argument is not checked itself. Safe
// code can't get an object to pass without an error, and code that is not
// safe can use std2 with any type.
template<typename T> void generic(T t) safe { }
template<typename T> void half(T t, M m) safe { } // expected-error {{calling destructor '~M'}}
template void half<int>(int, M) safe; // expected-note {{in instantiation of function template specialization 'half<int>' requested here}}
void call_generic() safe {
  generic(M()); // expected-error {{calling destructor '~M'}} expected-note {{'unsafe' block}}
}
void unsafe_code() {
  generic(M());
  auto b = std2::box<M>(M());
  std2::vector<M> v{};
  mut v.push_back(M());
}

// A box may hold an object of a derived class. Its destructor must be safe
// only if the one of the base is declared safe.
struct Base { virtual ~Base() = default; }; // expected-note {{'~Base' is declared here without 'safe'}}
struct SafeBase { virtual ~SafeBase() safe = default; };
struct Final final { virtual ~Final() = default; };
void base(std2::box<Base> b) safe { } // expected-error {{destroying 'std2::box<Base>' is unsafe in a safe context, because it may call an override of '~Base', which is not declared 'safe'}} \
                                      // expected-note {{qualify}}
void safe_base(std2::box<SafeBase> b, std2::box<Final> f) safe { }

// Types that own objects of their own type.
struct Tree { std2::vector<Tree> kids; std2::string name; };
struct BadTree { M m; std2::vector<BadTree> kids; };
struct Left; struct Right;
struct Left { std2::vector<Right> r; };
struct Right { std2::vector<Left> l; M m; };
void trees(Tree a,
           BadTree b, // expected-error {{destroying 'BadTree' is unsafe in a safe context, because it calls '~M'}}
           Left c,    // expected-error {{destroying 'Left' is unsafe in a safe context, because it calls '~M'}}
           Right d    // expected-error {{destroying 'Right' is unsafe in a safe context, because it calls '~M'}}
) safe { }

// Accepted: elements whose destructor is safe, unsafe-qualified ones, a
// manually_drop, which never destroys its value, borrows, and code that is
// not safe.
void accepted(std2::vector<Ok> a, std2::map<std2::string, std2::vector<Ok>> b,
              std2::vector<unsafe M> c, std2::vector<unsafe std::string> d,
              std2::manually_drop<M> e, unsafe M f, std2::vector<M>^ g,
              std2::condition_variable h, std2::latch i, std2::barrier j,
              std2::arc<std2::latch> k, std2::sender<Ok> l) safe { }
void not_safe(M m, std2::vector<M> v) { }

// A class outside std2 says what it owns with a phantom data member.
template<typename T>
struct my_box {
  T* unsafe p;
  T __phantom_data;
  ~my_box() safe { unsafe { delete p; } }
};
void mine(my_box<Ok> a, my_box<M> b) safe { } // expected-error {{destroying 'my_box<M>' is unsafe in a safe context, because it calls '~M'}} expected-note {{qualify}}
