// The relocation constructor `operator rel(T)`: a deleted one pins a type,
// so `rel` can't relocate it, nor a class with a pinned base or member. A
// destructor or relocation constructor may be `= trivial`.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s \
// RUN:   2>/dev/null | FileCheck %s

#feature on safety

// CHECK: struct Pinned {
// CHECK: {{^ }}operator rel(Pinned) noexcept = delete;
struct Pinned {
  int v;
  operator rel(Pinned) = delete; // expected-note {{its relocation constructor is deleted here}}
};

struct HasPinned {
  Pinned p; // expected-note {{member 'p' has pinned type 'Pinned'}}
  int x;
};

struct DerivesPinned : Pinned {}; // expected-note {{base class 'Pinned' is pinned}}

// CHECK: {{^ }}operator rel(Defaulted) noexcept = default;
struct Defaulted {
  int v;
  operator rel(Defaulted) = default;
};

// CHECK: {{^ }}operator rel(Trivial) noexcept safe = trivial;
struct Trivial {
  int *p;
  ~Trivial();
  operator rel(Trivial) = trivial;
};

struct UserDefined {
  int v;
  operator rel(UserDefined u) { v = u.v; }
};

void relocate(Pinned a, HasPinned b, DerivesPinned c, Defaulted d,
              Trivial t, UserDefined u) {
  Pinned a2 = rel a; // expected-error {{cannot relocate an object of type 'Pinned', which is pinned}}
  HasPinned b2 = rel b; // expected-error {{cannot relocate an object of type 'HasPinned', which is pinned}}
  DerivesPinned c2 = rel c; // expected-error {{cannot relocate an object of type 'DerivesPinned', which is pinned}}
  int x = rel b.x; // A subobject that isn't pinned can be relocated.
  Defaulted d2 = rel d;
  Trivial t2 = rel t;
  UserDefined u2 = rel u;
  drp a; // A pinned object can be dropped.
}

// A rel-expression on a pinned type is a substitution failure.
template <typename T>
int try_relocate(T t, decltype(rel t)* = nullptr) { return 1; }
template <typename T>
int try_relocate(...) { return 0; }
int sfinae(Pinned& p, Defaulted& d) {
  return try_relocate<Pinned>(0) + try_relocate<Defaulted>(cpy d);
}

// Templates: the pinned instantiation of a class template.
template <typename T>
struct Atomic {
  T v;
  operator rel(Atomic) = delete; // expected-note {{its relocation constructor is deleted here}}
};
void relocate_atomic(Atomic<int> a) {
  Atomic<int> b = rel a; // expected-error {{cannot relocate an object of type 'Atomic<int>', which is pinned}}
}

// Malformed relocation constructors.
struct Bad {
  operator rel(int); // expected-error {{'operator rel' must be a non-static member function taking one parameter of its class type by value}}
  operator rel(const Bad&); // expected-error {{'operator rel' must be a non-static member function taking one parameter of its class type by value}}
  static operator rel(Bad); // expected-error {{'operator rel' must be a non-static member function taking one parameter of its class type by value}}
};

// `= trivial` on a destructor: it runs no code, not even for members, and
// the class is trivially destructible.
struct Noisy {
  ~Noisy();
};
// CHECK: ~ManuallyDrop<T>() = trivial;
template <typename T>
struct ManuallyDrop {
  T t;
  ~ManuallyDrop() = trivial;
};
static_assert(!__is_trivially_destructible(Noisy));
static_assert(__is_trivially_destructible(ManuallyDrop<Noisy>));

struct NotSpecial {
  void f() = trivial; // expected-error {{only a destructor or a relocation constructor can be '= trivial'}}
};
