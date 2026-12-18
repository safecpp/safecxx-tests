// Lifetimes of template arguments in instantiated signatures, and
// outlives-constraints on type parameters ('T : static', 'T : a', 'a : T',
// 'T1 : T2', 'Ts... : static'). Every position a template parameter fills
// shares the lifetimes of its argument; a type-parameter constraint applies to
// those lifetimes, and is dropped when the argument has none.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s | FileCheck %s --check-prefix=PRINT

#feature on safety

// The positions filled by T share its argument's lifetime.
template<typename T> void two(T x, T y);
static_assert(__is_same(decltype(two<int^>), void/(t)(int^/t, int^/t)));
static_assert(!__is_same(decltype(two<int^>), void(int^, int^)));

// So the return type gets it too, with no elision needed.
template<typename T> T pick(T x, T y);
static_assert(__is_same(decltype(pick<int^>),
                        auto/(t)(int^/t, int^/t) -> int^/t));

// A borrow written around T has its own, elided lifetime.
template<typename T> void around(T^ x, T^ y);
static_assert(__is_same(decltype(around<int^>),
                        void/(a, b, t)(int^/t ^/a, int^/t ^/b)));

// PRINT: template <typename T> void to_static/(where T : static)(T x);
template<typename T> void to_static/(where T : static)(T x);
static_assert(__is_same(decltype(to_static<int^>), void(int^/static)));
static_assert(__is_same(decltype(to_static<int>), void(int)));

template<typename T> void outlives_a/(a where T : a)(int^/a r, T x);
static_assert(__is_same(decltype(outlives_a<int^>),
                        void/(a, t where t : a)(int^/a, int^/t)));
static_assert(__is_same(decltype(outlives_a<int>), void/(a)(int^/a, int)));

template<typename T> void a_outlives/(a where a : T)(int^/a r, T x);
static_assert(__is_same(decltype(a_outlives<int^>),
                        void/(a, t where a : t)(int^/a, int^/t)));

template<typename T1, typename T2> void pair/(where T1 : T2)(T1 x, T2 y);
static_assert(__is_same(decltype(pair<int^, int^>),
                        void/(a, b where a : b)(int^/a, int^/b)));
static_assert(__is_same(decltype(pair<int^, int>), void(int^, int)));

// Every lifetime of the argument is constrained.
template<typename T> void deep/(where T : static)(T x);
static_assert(__is_same(decltype(deep<int^ ^>), void(int^/static ^/static)));

// Packs: each element has its own lifetimes.
template<typename... Ts> void each(Ts... xs);
static_assert(__is_same(decltype(each<int^, int^>), void(int^, int^)));
// PRINT: template <typename ...Ts> void packed/(where Ts... : static)(Ts ...xs);
template<typename... Ts> void packed/(where Ts... : static)(Ts... xs);
static_assert(__is_same(decltype(packed<int^, int, int^>),
                        void(int^/static, int, int^/static)));

// std2.h separates the where-clause from the names with a comma.
template<class T> void comma/(a, where T : a)(int^/a, T);
static_assert(__is_same(decltype(comma<int^>),
                        void/(a, t where t : a)(int^/a, int^/t)));

// Member functions of class templates.
template<typename T> struct Holder {
  void set/(where T : static)(T x);
  void both(T a, T b);
};
static_assert(__is_same(decltype(&Holder<int^>::set),
                        void (Holder<int^>::*)(int^/static)));
static_assert(__is_same(decltype(&Holder<int^>::both),
                        void (Holder<int^>::*)/(t)(int^/t, int^/t)));

// Deduction from calls.
template<typename T> void take_static/(where T : static)(T x) { }
void calls(int^/static r, int x) {
  take_static(r);
  take_static(x);
}

#ifdef ERRORS
template<typename... Ts> void no_dots/(where Ts : static)(Ts... xs); // expected-error {{template parameter pack 'Ts' needs '...' in an outlives-constraint}}
template<typename T> void extra_dots/(where T... : static)(T x);     // expected-error {{'...' follows 'T', which is not a template parameter pack}}
template<typename T> void unknown/(where U : static)(T x);          // expected-error {{'U' is not a lifetime parameter of this list}}
#endif
