// A braced list makes a std2::initializer_list that borrows the array that
// holds its elements. The array lasts until the end of the full-expression, or
// as long as the variable that the list initializes.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using std2::initializer_list;

struct noisy {
  int value;
  ~noisy() safe {}
};

template<class T> initializer_list<T> pass(initializer_list<T> l) safe { return rel l; }
template<class T> void use(initializer_list<T> l) safe {}

void through_call() safe {
  initializer_list<int> l = pass<int>({1, 2, 3}); // expected-error {{a temporary goes out of scope while it is still borrowed}} expected-note {{mutable borrow of a temporary created here}}
  use(rel l); // expected-note {{borrow later used here, through 'l'}}
}

void through_call_noisy() safe {
  initializer_list<noisy> l = pass<noisy>({noisy{1}}); // expected-error {{a temporary goes out of scope while it is still borrowed}} expected-note {{mutable borrow of a temporary created here}}
} // expected-note {{borrow later used here, through 'l'}}

void assigned() safe {
  initializer_list<int> l{};
  l = {1, 2, 3}; // expected-error {{a temporary goes out of scope while it is still borrowed}} expected-note {{mutable borrow of a temporary created here}}
  use(rel l); // expected-note {{borrow later used here, through 'l'}}
}

void assigned_noisy() safe {
  initializer_list<noisy> l{};
  l = {noisy{1}}; // expected-error {{a temporary goes out of scope while it is still borrowed}} expected-note {{mutable borrow of a temporary created here}}
} // expected-note {{borrow later used here, through 'l'}}

auto returned/(a)(const int^/a) safe -> initializer_list<int>/a {
  return {1, 2, 3}; // expected-error {{a temporary goes out of scope while it is still borrowed}} expected-note {{mutable borrow of a temporary created here}} \
                    // expected-warning {{returning address of local temporary object}}
}

auto returned_variable/(a)(const int^/a) safe -> initializer_list<int>/a {
  initializer_list<int> l = {1, 2, 3}; // expected-note {{mutable borrow of a temporary created here}}
  return rel l; // expected-error {{a temporary goes out of scope while it is still borrowed}}
}

initializer_list<std2::string_view> returned_views/(a)(const std2::string^/a s) safe {
  return { s.str(), s.str() }; // expected-error {{a temporary goes out of scope while it is still borrowed}} expected-note {{mutable borrow of a temporary created here}} \
                               // expected-warning {{returning address of local temporary object}}
}

struct holder/(a) {
  initializer_list<int>/a list;
};
void aggregate_member() safe {
  holder h{ {1, 2, 3} };
  use(rel h.list);
}

void loop(bool b) safe {
  initializer_list<int> l{};
  while (b) {
    use(rel l); // expected-note {{borrow later used here, through 'l'}}
    l = {1, 2}; // expected-error {{a temporary goes out of scope while it is still borrowed}} expected-note {{mutable borrow of a temporary created here}}
  }
}

// The elements keep what they borrow borrowed.
void elements_borrow() safe {
  std2::string s("a");
  initializer_list<std2::string_view> l = { s }; // expected-note {{shared borrow of 's' created here}}
  s = std2::string("b"); // expected-error {{cannot write to 's' while it is borrowed}}
  use(rel l); // expected-note {{borrow later used here, through 'l'}}
}

void good() safe {
  use<int>({1, 2, 3});
  initializer_list<int> l = {1, 2, 3};
  use(rel l);
  initializer_list<noisy> n = {noisy{1}, noisy{2}};
  initializer_list<noisy> unused = {noisy{1}, noisy{2}};
  use(rel n);
  use(pass<noisy>({noisy{1}}));
  std::size_t k = pass<noisy>({noisy{1}}).size();
  k = initializer_list<noisy>{noisy{1}, noisy{2}}.size();
  // The array outlives the destructor of a list that is a temporary.
  pass<noisy>({noisy{1}});
  k += k ? pass<noisy>({noisy{1}}).size() : 0;
  l = {4, 5};
  std2::vector<int> v{1, 2, 3};
  std2::vector<std2::string> w{std2::string("a")};
  initializer_list<int> m = {1};
  l = rel m;
  use(rel l);
}

void copied() safe {
  initializer_list<int> a = {1};
  initializer_list<int> b = {2};
  b = a; // expected-error {{overload resolution selected deleted operator '='}}
         // expected-note@*:* {{candidate function has been explicitly deleted}}
}
