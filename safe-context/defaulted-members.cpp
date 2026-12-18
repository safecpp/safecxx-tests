// A defaulted special member (implicit or '= default') is safe to call when
// its definition performs only safe operations: every subobject's special
// member it calls is safe.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Legacy {
  Legacy();
  Legacy(const Legacy &);
  ~Legacy();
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
  int j;
};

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
                 // expected-error {{calling destructor '~HoldsLegacy', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  unsafe { HoldsLegacy in_block; }
}
