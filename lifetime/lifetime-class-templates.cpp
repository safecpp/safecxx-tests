// Lifetimes and class templates (the November 2024 post-submission model):
// a class template specialization invents a lifetime parameter for each
// lifetime binder of its type template arguments, after its named ones, and
// lifetimes written on template arguments are hoisted onto those parameters.
// Specializations are matched on template arguments without lifetimes. A
// named class lifetime must be used by a non-static data member.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s

#feature on safety

template<typename T> struct Box { T value; };
template<typename T0, typename T1> struct Pair { T0 first; T1 second; };
class view/(a) { const int^/a p; };

// Box<int^> has one invented lifetime parameter; Box<int> has none.
static_assert(__is_same(void(Box<int^>), void/(a)(Box<int^>/a)));
static_assert(__is_same(void(Box<int>), void(Box<int>)));
// Pair<view, int^> has two: view's named one and the borrow's.
static_assert(__is_same(void(Pair<view, int^>),
                        void/(a, b)(Pair<view, int^>/a/b)));

// A lifetime written on a template argument is hoisted onto the
// specialization.
static_assert(__is_same(void/(a)(Box<int^/a>), void/(a)(Box<int^>/a)));
static_assert(__is_same(void/(a, b)(Pair<int^/a, int^/b>),
                        void/(a, b)(Pair<int^, int^>/a/b)));
static_assert(!__is_same(void/(a, b)(Pair<int^/a, int^/b>, int^/a),
                         void/(a, b)(Pair<int^, int^>/b/a, int^/a)));

// The type of an object doesn't depend on its lifetimes.
static_assert(__is_same(Box<int^/static>, Box<int^>));

// Return elision through an invented lifetime.
static_assert(__is_same(Box<int^>(int^), auto/(a)(int^/a) -> Box<int^>/a));

// Nested specializations: Box<Box<int^>> has Box<int^>'s lifetime.
static_assert(__is_same(void/(a)(Box<Box<int^/a>>),
                        void/(a)(Box<Box<int^>>/a)));

// Specialization matching ignores lifetimes.
template<typename T, typename U> struct same { static constexpr bool value = false; };
template<typename T> struct same<T, T> { static constexpr bool value = true; };
static_assert(same<int^/static, int^>::value);
void matching/(a, b)(int^/a x, int^/b y) {
  static_assert(same<int^/a, int^/b>::value);
}

// A named lifetime used by a data member.
template<typename T> class span/(a) { const T^/a data; };
static_assert(__is_same(void(span<int>), void/(a)(span<int>/a)));
static_assert(__is_same(void(span<int^>), void/(a, b)(span<int^>/a/b)));

#ifdef ERRORS
extern Box<int>/static no_lifetimes;      // expected-error {{lifetime arguments on type 'Box<int>', which has no lifetime parameters}}
extern Box<int^>/static/static too_many;  // expected-error {{too many lifetime arguments for class type 'Box<int ^>' (expected at most 1)}}

class unused/(a, b) { const int^/a p; };  // expected-error {{lifetime parameter 'b' of 'unused' is not used by any non-static data member}}
template<typename T> class unused_t/(a) { T value; }; // expected-error {{lifetime parameter 'a' of 'unused_t' is not used by any non-static data member}}
#endif
