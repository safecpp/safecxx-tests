// The condition of unsafe::send / unsafe::sync on a class template is
// evaluated when the property is asked for, not when the class is
// instantiated. A class may therefore hold a container of itself, directly
// or through another template, and the container's property follows its
// element's. A class reached again from itself is taken to have the
// property, so only its other members decide.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety
namespace std2 { interface send {}; interface sync {}; }

template<class T> struct Entry { int key; T value; };

template<class T>
struct [[unsafe::send(T~is_send), unsafe::sync(T~is_sync)]] Vec {
  T* unsafe p;
  // A member class whose condition names the enclosing template's parameter.
  struct [[unsafe::send(false), unsafe::sync(T~is_sync)]] Guard { T* unsafe q; };
};

struct [[unsafe::send(false), unsafe::sync(false)]] Local { int x; };

// No recursion.
static_assert(Vec<int>~is_send && Vec<int>~is_sync);
static_assert(!(Vec<int*>~is_send));
static_assert(!(Vec<Local>~is_send) && !(Vec<Local>~is_sync));
static_assert(Vec<Vec<int>>~is_send && !(Vec<Vec<Local>>~is_send));
static_assert(!(Vec<int>::Guard~is_send) && Vec<int>::Guard~is_sync);
static_assert(!(Vec<Local>::Guard~is_sync));

// A class that holds a container of itself.
struct Tree { int x; Vec<Tree> kids; };
static_assert(Tree~is_send && Tree~is_sync);

// The same through another template, which must not be instantiated while
// the class is incomplete.
struct Json { Vec<Entry<Json>> members; };
static_assert(Json~is_send && Json~is_sync);

// Recursive, with another member that decides.
struct BadTree { Local tag; Vec<BadTree> kids; };
static_assert(!(BadTree~is_send) && !(BadTree~is_sync));
struct RawTree { int* p; Vec<RawTree> kids; };
static_assert(!(RawTree~is_send));

// Mutual recursion.
struct B;
struct A { Vec<B> bs; };
struct B { Vec<A> as; int n; };
static_assert(A~is_send && B~is_send);
struct D;
struct C { Vec<D> ds; };
struct D { Vec<C> cs; Local tag; };
static_assert(!(C~is_send) && !(D~is_send));

// In a template, asked of a dependent type and then instantiated.
template<class T> constexpr bool sendable = Vec<T>~is_send;
static_assert(sendable<int> && !sendable<Local> && sendable<Tree>);
