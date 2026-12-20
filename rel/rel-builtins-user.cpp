// __rel_read and __rel_write relocate as bytes, so they refuse a type whose
// relocation runs a user-defined relocation constructor, its own or a base's
// or member's: copying the bytes would skip a constructor that may keep an
// invariant, such as a pointer into the object itself. A relocation
// constructor that is defaulted or '= trivial' relocates as bytes, and an
// 'unsafe'-qualified object is relocated as bytes on its author's word.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct User {
  int v;
  operator rel(User u) { v = u.v; }
};

struct HasUser {
  User u;
};

struct DerivesUser : User {};

struct ArrayOfUser {
  User a[2];
};

// A defaulted relocation constructor relocates the members, so a member's
// user-defined one still runs.
struct DefaultedHasUser {
  User u;
  operator rel(DefaultedHasUser) = default;
};

struct TrivialHasUser {
  User u;
  operator rel(TrivialHasUser) = trivial;
};

struct Defaulted {
  int v;
  operator rel(Defaulted) = default;
};

void direct(User* u, HasUser* h, DerivesUser* d, ArrayOfUser* a,
            DefaultedHasUser* dh, TrivialHasUser* t, Defaulted* f,
            unsafe User* uu) {
  User a1 = __rel_read(u); // expected-error {{'__rel_read' cannot relocate an object of type 'User': relocating it runs a user-defined relocation constructor, and the builtin copies bytes}}
  __rel_write(u, User{1}); // expected-error {{'__rel_write' cannot relocate an object of type 'User'}}
  HasUser a2 = __rel_read(h); // expected-error {{cannot relocate an object of type 'HasUser'}}
  DerivesUser a3 = __rel_read(d); // expected-error {{cannot relocate an object of type 'DerivesUser'}}
  ArrayOfUser a4 = __rel_read(a); // expected-error {{cannot relocate an object of type 'ArrayOfUser'}}
  DefaultedHasUser a5 = __rel_read(dh); // expected-error {{cannot relocate an object of type 'DefaultedHasUser'}}
  TrivialHasUser a6 = __rel_read(t);
  Defaulted a7 = __rel_read(f);
  unsafe User a8 = __rel_read(uu);
}

template<class T>
constexpr bool relocates_as_bytes_v = sizeof(__rel_read(static_cast<T*>(nullptr))) != 0; // expected-error {{'__rel_read' cannot relocate an object of type 'HasUser'}}

static_assert(relocates_as_bytes_v<Defaulted>);
static_assert(relocates_as_bytes_v<TrivialHasUser>);
static_assert(relocates_as_bytes_v<HasUser>); // expected-note {{in instantiation of}}
