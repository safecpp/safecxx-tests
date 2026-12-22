// A function declared both '= default' and 'safe' is called from safe code
// on the strength of its type, so its definition is checked when it is
// built: every subobject operation it performs must be safe.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Checked {
  Checked() safe;
  Checked(const Checked &) safe;
  Checked &operator=(const Checked &) safe;
  ~Checked() safe;
  bool operator==(const Checked &) const safe;
};

// Each of these has one special member that is not safe.
struct LegacyDefault {
  LegacyDefault();
  LegacyDefault(const LegacyDefault &) safe;
  LegacyDefault &operator=(const LegacyDefault &) safe;
  ~LegacyDefault() safe;
};
struct LegacyCopy {
  LegacyCopy() safe;
  LegacyCopy(const LegacyCopy &);
  LegacyCopy &operator=(const LegacyCopy &) safe;
  ~LegacyCopy() safe;
};
struct LegacyAssign {
  LegacyAssign() safe;
  LegacyAssign(const LegacyAssign &) safe;
  LegacyAssign &operator=(const LegacyAssign &);
  ~LegacyAssign() safe;
};
struct LegacyDtor {
  LegacyDtor() safe;
  LegacyDtor(const LegacyDtor &) safe;
  LegacyDtor &operator=(const LegacyDtor &) safe;
  ~LegacyDtor();
};
struct LegacyEq {
  bool operator==(const LegacyEq &) const;
};

// Accepted: every member's operation is safe. The array is copied by the
// assignment with a memory builtin, and copying a pointer is safe.
struct Good {
  Good() safe = default;
  Good(const Good &) safe = default;
  Good &operator=(const Good &) safe = default;
  ~Good() safe = default;
  bool operator==(const Good &) const safe = default;
  Checked c;
  int a[4] = {};
  int *p = nullptr;
};

struct BadDefault {
  BadDefault() safe = default; // expected-error {{calling constructor 'LegacyDefault', which is not 'safe', is unsafe in a safe context}}
  LegacyDefault m;
};
struct BadCopy {
  BadCopy() safe = default;
  BadCopy(const BadCopy &) safe = default; // expected-error {{calling constructor 'LegacyCopy', which is not 'safe', is unsafe in a safe context}}
  LegacyCopy m;
};
struct BadAssign {
  BadAssign() safe = default;
  BadAssign &operator=(const BadAssign &) safe = default; // expected-error {{calling 'operator=', which is not 'safe', is unsafe in a safe context}}
  LegacyAssign m;
};
struct BadDtor {
  BadDtor() safe = default;
  ~BadDtor() safe = default; // expected-error {{calling destructor '~LegacyDtor', which is not 'safe', is unsafe in a safe context}}
  LegacyDtor m;
};
struct BadBase : LegacyDtor {
  BadBase() safe = default;
  ~BadBase() safe = default; // expected-error {{calling destructor '~LegacyDtor', which is not 'safe', is unsafe in a safe context}}
};
struct BadEq {
  bool operator==(const BadEq &) const safe = default; // expected-error {{calling 'operator==', which is not 'safe', is unsafe in a safe context}}
  LegacyEq m;
};

// A class template's member is checked when it is defined for a
// specialization.
template <class T> struct Wrap {
  Wrap() safe = default; // expected-error {{calling constructor 'LegacyDefault', which is not 'safe', is unsafe in a safe context}}
  T m;
};

void use() safe {
  Good g;
  Good h = cpy g;
  h = cpy g;
  mut h.operator=(g);
  bool same = g == h;

  BadDefault d; // expected-note {{in defaulted default constructor for 'BadDefault' first required here}}
  BadCopy c;
  BadCopy c2 = cpy c; // expected-note {{in defaulted copy constructor for 'BadCopy' first required here}}
  BadAssign a, a2;
  // 'a = cpy a2' relocates the copy into 'a'; the operator is called by name.
  mut a.operator=(a2); // expected-note {{in defaulted copy assignment operator for 'BadAssign' first required here}}
  BadDtor t; // expected-note {{in defaulted destructor for 'BadDtor' first required here}}
  BadBase b; // expected-note {{in defaulted destructor for 'BadBase' first required here}}
  BadEq e, e2;
  bool eq = e == e2; // expected-note {{in defaulted equality comparison operator for 'BadEq' first required here}}

  Wrap<Checked> ok;
  Wrap<LegacyDefault> bad; // expected-note {{in defaulted default constructor for 'Wrap<LegacyDefault>' first required here}}
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@19 2 {{'LegacyDefault' is declared here without 'safe'}}
// expected-note@26 {{'LegacyCopy' is declared here without 'safe'}}
// expected-note@33 {{'operator=' is declared here without 'safe'}}
// expected-note@40 2 {{'~LegacyDtor' is declared here without 'safe'}}
// expected-note@43 {{'operator==' is declared here without 'safe'}}
