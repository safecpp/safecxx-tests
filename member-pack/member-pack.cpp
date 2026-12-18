// Member packs: 'Ts... m;' in a class template declares one non-static data
// member per pack element. Inside the class 'm' is a pack: it is expanded by
// folds, pack expansions, pack indexing and 'sizeof...'. The members are not
// reachable by name from outside the class. Semantics follow Circle 226.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Wno-c++26-extensions %s

#feature on safety

template<typename... Ts>
struct S {
  Ts... m;
  constexpr int sum() const { return (... + m); }
  constexpr int second() const { return m...[1]; }
  constexpr int count() const { return sizeof...(m); }
  constexpr int via_this() const { return (0 + ... + this->m); }
  int via_self(const self^) safe { return (0 + ... + self.m); }
};

template<typename... Ts>
struct Mixed {
  int first;
  Ts... m;
  double last;
  constexpr int middle() const { return (0 + ... + m); }
};

template<typename... Ts>
int call(Ts... args);

template<typename... Ts>
struct Forward {
  Ts... m;
  int go() const { return call(m...); }
};

template<typename... Ts>
struct Pointers {
  const Ts*... m;
  int first() const { return *m...[0]; }
};

constexpr S<int, int, int> s { 1, 2, 3 };
static_assert(s.sum() == 6);
static_assert(s.second() == 2);
static_assert(s.count() == 3);
static_assert(s.via_this() == 6);
static_assert(sizeof(S<int, double, char>) == 24);
static_assert(sizeof(S<>) == 1);
static_assert(S<>{}.count() == 0);
static_assert(__is_aggregate(S<int>));
static_assert(__is_trivially_copyable(S<int, int>));
static_assert(__is_standard_layout(S<int, int>));

constexpr Mixed<int, int> mx { 1, 2, 3, 4.5 };
static_assert(mx.first == 1 && mx.last == 4.5);
static_assert(mx.middle() == 5);
static_assert(sizeof(Mixed<char, char>) == 16);

int use_forward(Forward<int, long> f) { return f.go(); }
int use_self(S<int, int> x) { return x.via_self(); }
int use_pointers(Pointers<int, char> p) { return p.first(); }

int outside(S<int, int> x) {
  return x.m; // expected-error {{no member named 'm' in 'S<int, int>'}}
}

template<typename... Ts>
struct Unexpanded {
  Ts... m;
  int f() const { return m; } // expected-error {{expression contains unexpanded parameter pack 'Ts'}}
};

template<typename... Ts>
struct Errors {
  static Ts... a;    // expected-error {{only non-static data members can be member packs}} \
                     // expected-error {{declaration type contains unexpanded parameter pack 'Ts'}}
  int... b;          // expected-error {{type 'int' of member pack does not contain any unexpanded parameter packs}}
  Ts... c = { };     // expected-error {{a member pack cannot have a default member initializer}}
  Ts... d : 3;       // expected-error {{a member pack cannot have a bit-field width}}
};
