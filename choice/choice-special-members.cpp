// Special members of a choice with payloads of class type. The copy and move
// constructors and the destructor act on the payload the tag selects, so a
// choice is copyable, movable and destructible when its payloads are, even
// though a union holding them would not be. Assignment destroys the target's
// payload and constructs the source's, so it needs the payloads' constructors
// and destructors, not their assignment operators.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct S {
  S(int);
  S(const S&);
  S(S&&);
  ~S();
};

struct NoCopy {
  NoCopy(int);
  NoCopy(const NoCopy&) = delete; // expected-note {{'NoCopy' has been explicitly marked deleted here}}
  NoCopy(NoCopy&&);
};

struct NoDtor {
  NoDtor(int);
  ~NoDtor() = delete; // expected-note {{'~NoDtor' has been explicitly marked deleted here}}
};

struct NoAssign {
  NoAssign(int);
  NoAssign& operator=(const NoAssign&) = delete;
};

struct NothrowS {
  NothrowS(const NothrowS&) noexcept;
  NothrowS(NothrowS&&) noexcept;
  ~NothrowS();
};

choice C { a, b(S), c(int) };
static_assert(!__is_trivially_copyable(C));
static_assert(!__is_trivially_destructible(C));
static_assert(__is_constructible(C, const C&));
static_assert(__is_constructible(C, C&&));
static_assert(__is_assignable(C&, const C&));
static_assert(__is_assignable(C&, C&&));
static_assert(__is_destructible(C));

// Array payloads are copied element-wise.
choice Arr { pair(S[2]) };
static_assert(__is_constructible(Arr, const Arr&));
static_assert(__is_destructible(Arr));

// A payload that can only be moved makes the choice move-only.
choice N { n(NoCopy) }; // expected-note {{copy constructor of 'N' is implicitly deleted because field 'n' has a deleted copy constructor}}
static_assert(!__is_constructible(N, const N&));
static_assert(__is_constructible(N, N&&));
static_assert(!__is_assignable(N&, const N&));
static_assert(__is_assignable(N&, N&&));

// A payload without a destructor makes the choice indestructible.
choice D { d(NoDtor) };
static_assert(!__is_destructible(D));

// The payload's assignment operator is never used.
choice A { x(NoAssign) };
static_assert(__is_assignable(A&, const A&));

// The exception specifications follow the payloads' constructors and
// destructors.
choice X { x(NothrowS), y(int) };
static_assert(!__is_nothrow_constructible(C, C&&));
static_assert(!__is_nothrow_assignable(C&, C&&));
static_assert(__is_nothrow_constructible(X, X&&));
static_assert(__is_nothrow_assignable(X&, X&&));

// A choice whose payloads are trivial stays trivial.
choice T { t(int), u(double) };
static_assert(__is_trivially_copyable(T));
static_assert(__is_trivially_destructible(T));

N copy_n(const N& n) {
  return cpy n; // expected-error {{call to implicitly-deleted copy constructor of 'N'}}
}

void make_d() {
  D d = .d(1); // expected-error {{attempt to use a deleted function}}
}
