// A defaulted special member (implicit or '= default') is safe to call when
// its definition performs only safe operations: every subobject's special
// member it calls is safe.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Legacy {
  Legacy();
  Legacy(const Legacy &);
  ~Legacy(); // expected-note {{'~Legacy' is declared here without 'safe'}}
};

struct Checked {
  Checked() safe;
  Checked(const Checked &) safe;
  Checked &operator=(const Checked &) safe;
  ~Checked() safe;
};

struct HoldsChecked {
  Checked c;
  int i = 0;
};

struct DerivesChecked : Checked {
  int j = 0;
};

// Default-initializing a class whose defaulted default constructor leaves a
// member without a value is an error; value-initialization zero-fills the
// object first, so it is fine. A class holding such a member is reported
// where it is default-initialized, naming the member that holds it.
struct LeavesMember : Checked {
  int k; // expected-note {{member 'k' declared here}}
};

struct HoldsLeavesMember {
  LeavesMember m; // expected-note {{member 'm' declared here}}
};

void default_initialize() safe {
  LeavesMember a; // expected-error {{default-initializing 'LeavesMember' leaves member 'k' without a value; value-initialize it with '{}'}}
  LeavesMember b{};
  HoldsLeavesMember c; // expected-error {{default-initializing 'HoldsLeavesMember' leaves member 'm' without a value}}
  HoldsLeavesMember d{};
}

struct ExplicitlyDefaulted {
  ExplicitlyDefaulted() = default;
  ExplicitlyDefaulted(const ExplicitlyDefaulted &) = default;
  Checked c;
};

struct HoldsLegacy {
  Legacy l;
};

struct Nested {
  HoldsChecked h;
  DerivesChecked d;
};

void use() safe {
  HoldsChecked a;
  HoldsChecked b = cpy a;
  b = cpy a;
  DerivesChecked d{};
  ExplicitlyDefaulted e;
  ExplicitlyDefaulted f = cpy e;
  Nested n;

  HoldsLegacy l; // expected-error {{calling constructor 'HoldsLegacy', which is not 'safe', is unsafe in a safe context}} \
                 // expected-error {{destroying 'HoldsLegacy' is unsafe in a safe context, because it calls '~Legacy', which is not 'safe'}} expected-note {{wrap the statement in an 'unsafe' block}}
  unsafe { HoldsLegacy in_block; }
}
