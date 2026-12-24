// An impl method promises at least what the interface's method does, and needs
// no more: code that only knows the interface relies on its declaration.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety

interface I {
  int plain(const self^) safe; // expected-note {{'I::plain' declared here}}
  void take(self^, const int^ x) safe; // expected-note 2 {{'I::take' declared here}}
  void two/(a, b)(const self^, const int^/a x, const int^/b y) safe;
  auto pick/(a, b)(const self^, const int^/a x, const int^/b y) safe -> const int^/a; // expected-note 2 {{'I::pick' declared here}}
  auto fixed(const self^) safe -> const int^/static; // expected-note {{'I::fixed' declared here}}
  void put/(a, b, where a: b)(const self^, const int^/b^ to, const int^/a x) safe;
  void both/(a, b)(const self^, const int^/a^ x, const int^/b^ y) safe; // expected-note 2 {{'I::both' declared here}}
  void unsafe_one(const self^);
};

// The same signatures, with other names.
struct Same {};
impl Same : I {
  int plain(const self^) safe override { return 1; }
  void take(self^, const int^ x) safe override {}
  void two/(c, d)(const self^, const int^/c x, const int^/d y) safe override {}
  auto pick/(d, c)(const self^, const int^/d x, const int^/c y) safe -> const int^/d override { return x; }
  auto fixed(const self^) safe -> const int^/static override { static const int k = 1; return ^k; }
  void put/(b, a, where b: a)(const self^, const int^/a^ to, const int^/b x) safe override { *to = x; }
  void both/(c, d)(const self^, const int^/c^ x, const int^/d^ y) safe override {}
  void unsafe_one(const self^) override {}
};

// More general: a safe function for one that isn't, a result that lives
// longer, one lifetime for two that a caller can shorten to it, and a bound
// left out.
struct General {};
impl General : I {
  int plain(const self^) noexcept safe override { return 1; }
  void take(self^, const int^ x) safe override {}
  void two/(a)(const self^, const int^/a x, const int^/a y) safe override {}
  auto pick(const self^, const int^ x, const int^ y) safe -> const int^/static override { static const int k = 1; return ^k; }
  auto fixed(const self^) safe -> const int^/static override { static const int k = 1; return ^k; }
  void put(const self^, const int^^ to, const int^ x) safe override {}
  void both/(c, d)(const self^, const int^/c^ x, const int^/d^ y) safe override {}
  void unsafe_one(const self^) safe override {}
};

struct NotSafe {};
impl NotSafe : I {
  int plain(const self^) override { return 1; }
  // expected-error@-1 {{'impl<NotSafe, I>::plain' implements 'I::plain', which is declared 'safe', so it must be declared 'safe' too}}
  // expected-note@-2 {{declare it 'safe'}}
  // CHECK: fix-it:{{.*}}:{[[@LINE-3]]:25-[[@LINE-3]]:25}:" safe"
  void take(self^, const int^/static x) safe override {}
  // expected-error@-1 {{'impl<NotSafe, I>::take' needs the lifetime of 'x' to be '/static', which 'I::take' does not promise}}
  void two/(a, b, where a: b)(const self^, const int^/a x, const int^/b y) safe override {}
  auto pick/(a, b)(const self^, const int^/a x, const int^/b y) safe -> const int^/b override { return y; }
  // expected-error@-1 {{'impl<NotSafe, I>::pick' needs '/b' to outlive '/a', which 'I::pick' does not promise}}
  auto fixed/(s)(const self^/s) safe -> const int^/s override { static const int k = 1; return ^k; }
  // expected-error@-1 {{'impl<NotSafe, I>::fixed' needs the lifetime of 'self' to be '/static', which 'I::fixed' does not promise}}
  // The caller can shorten the lifetime of a shared borrow to meet a bound, but
  // not a lifetime under a mutable borrow.
  void put/(a)(const self^, const int^/a^ to, const int^/a x) safe override {}
  void both/(a, b, where a: b)(const self^, const int^/a^ x, const int^/b^ y) safe override {}
  // expected-error@-1 {{'impl<NotSafe, I>::both' needs '/a' to outlive '/b', which 'I::both' does not promise}}
  void unsafe_one(const self^) override {}
};

// One lifetime for both arguments, returned: the caller of I::pick was
// promised that only the first matters.
struct Joined {};
impl Joined : I {
  int plain(const self^) safe override { return 1; }
  void take(self^, const int^/static x) safe override {}
  // expected-error@-1 {{'impl<Joined, I>::take' needs the lifetime of 'x' to be '/static'}}
  void two(const self^, const int^ x, const int^ y) safe override {}
  auto pick/(a)(const self^, const int^/a x, const int^/a y) safe -> const int^/a override { return x; }
  // expected-error@-1 {{'impl<Joined, I>::pick' needs '/b' to outlive '/a', which 'I::pick' does not promise}}
  auto fixed(const self^) safe -> const int^/static override { static const int k = 1; return ^k; }
  void put/(a, b, where b: a)(const self^, const int^/b^ to, const int^/a x) safe override {}
  void both/(a)(const self^, const int^/a^ x, const int^/a^ y) safe override {}
  // expected-error@-1 {{'impl<Joined, I>::both' needs '/a' to outlive '/b', which 'I::both' does not promise}}
  void unsafe_one(const self^) override {}
};

// What the interface's types imply, the impl may rely on.
interface Nested {
  void f/(a, b)(const self^, const int^/a^/b x) safe;
};
impl Same : Nested {
  void f/(a, b, where a: b)(const self^, const int^/a^/b x) safe override {}
};

// The lifetimes of the implementing type, through associated types.
interface Source {
  typename item;
  auto next(self^) safe -> item;
  auto peek/(s)(const self^/s) safe -> const item^/s;
};
template<class T> struct Slot { T value; };
template<class T+>
impl Slot<T> : Source {
  using item = T;
  auto next(self^) safe -> T override { return cpy self->value; }
  auto peek/(s)(const self^/s) safe -> const T^/s override { return ^const self->value; }
};
static_assert(impl<Slot<int>, Source>);
static_assert(impl<Slot<const int^>, Source>);

// A template impl is checked for each type it is instantiated for.
interface Keep {
  typename item;
  void keep(self^, item x) safe; // expected-note {{'Keep::keep' declared here}}
};
template<class T+>
impl Slot<T> : Keep {
  using item = const T^;
  void keep(self^, const T^/static x) safe override {} // expected-error {{to be '/static', which 'Keep::keep' does not promise}}
};
static_assert(impl<Slot<long>, Keep>); // expected-note {{in instantiation of template class 'impl<Slot<long>, Keep>' requested here}}

// An associated type that borrows self has a lifetime the interface can't
// name, so it promises nothing about it.
interface Views {
  typename view;
  auto look(const self^) safe -> view;
  auto any/(r)(const self^) safe -> const int^/r; // expected-note {{'Views::any' declared here}}
};
struct Whole { int value = 0; };
struct Part/(a) { const int^/a p; };
impl Whole : Views {
  using view = Part;
  auto look(const self^) safe -> Part override { return Part{^const self->value}; }
  auto any(const self^) safe -> const int^ override { return ^const self->value; } // expected-error {{'impl<Whole, Views>::any' needs the lifetime of 'self' to outlive '/r', which 'Views::any' does not promise}}
};
