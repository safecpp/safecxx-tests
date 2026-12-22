// An override of a safe function must be safe, since safe code reaches it
// through the base class. A destructor the compiler defines is accepted when
// all it does is safe.
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety

void legacy();

struct Base {
  virtual ~Base() safe; // expected-note 6 {{overridden virtual function is here}}
  virtual int get(int i) const safe; // expected-note 2 {{overridden virtual function is here}}
  virtual int pure(int i) safe = 0; // expected-note {{overridden virtual function is here}}
};

struct NotSafe : Base {
  int get(int i) const override; // expected-error {{'get' overrides a safe function, so it must be declared 'safe' too}} \
                                 // expected-note {{declare it 'safe'}}
  // CHECK: fix-it:{{.*}}:{[[#@LINE-2]]:23-[[#@LINE-2]]:23}:" safe"
  int pure(int i) noexcept override; // expected-error {{'pure' overrides a safe function}} expected-note {{declare it 'safe'}}
  // CHECK: fix-it:{{.*}}:{[[#@LINE-1]]:27-[[#@LINE-1]]:27}:" safe"
};

struct Safe : Base {
  int get(int i) const safe override { return i; } // expected-note {{overridden virtual function is here}}
  int pure(int i) safe override { return i; } // expected-note 2 {{overridden virtual function is here}}
};

// Overriding the safe override of a safe function.
struct Third : Safe {
  int pure(int i) override; // expected-error {{'pure' overrides a safe function}} expected-note {{declare it 'safe'}}
};

// A safe function may override one that is not.
struct LegacyBase {
  virtual ~LegacyBase(); // expected-note {{'~LegacyBase' is declared here without 'safe'}}
  virtual void run();
};
struct SafeDerived : LegacyBase {
  ~SafeDerived() safe { }  // expected-error {{calling destructor '~LegacyBase', which is not 'safe'}}
  void run() safe override;
};

// Overriding both kinds.
struct Interface { virtual int get(int i) const; };
struct Both : Interface, Safe {
  int get(int i) const override; // expected-error {{'get' overrides a safe function}} expected-note {{declare it 'safe'}}
};

template<typename T>
struct Holder : Base {
  T value;
  int get(int i) const override; // expected-error {{'get' overrides a safe function}} expected-note {{declare it 'safe'}}
  int pure(int i) safe override;
};

template<typename T>
struct Dependent : T {
  int pure(int i) override; // expected-error {{'pure' overrides a safe function}} expected-note {{declare it 'safe'}}
};
template struct Dependent<Safe>; // expected-note {{in instantiation of template class 'Dependent<Safe>' requested here}}

// Destructors.
struct Member { ~Member(); }; // expected-note 3 {{'~Member' is declared here without 'safe'}}

struct ImplicitSafe : Safe { int n; };
struct DefaultedSafe : Safe { ~DefaultedSafe() override = default; };
struct UserSafe : Safe { ~UserSafe() safe { } };
struct ExemptMember : Safe { unsafe Member m; };

struct UserNotSafe : Safe {
  ~UserNotSafe() { legacy(); } // expected-error {{'~UserNotSafe' overrides a safe function}} expected-note {{declare it 'safe'}}
};
struct OutOfLine : Safe {
  ~OutOfLine(); // expected-error {{'~OutOfLine' overrides a safe function}} expected-note {{declare it 'safe'}}
};
OutOfLine::~OutOfLine() = default;

// Through an implicit destructor, which has no 'safe' of its own.
struct ThroughImplicit : ImplicitSafe {
  ~ThroughImplicit(); // expected-error {{'~ThroughImplicit' overrides a safe function}} expected-note {{declare it 'safe'}}
};

// A destructor the compiler defines is checked when it is defined, which any
// use of the class's vtable needs.
struct ImplicitUnsafe : Safe { // expected-error {{the destructor of 'ImplicitUnsafe' overrides a safe destructor, but it calls '~Member', which is not 'safe'}}
  Member m;
};
struct DefaultedUnsafe : ImplicitSafe {
  Member m[2];
  ~DefaultedUnsafe() override = default; // expected-error {{the destructor of 'DefaultedUnsafe' overrides a safe destructor}}
};
template<typename T>
struct Field : Safe { T value; }; // expected-error {{the destructor of 'Field<Member>' overrides a safe destructor}}

void construct() {
  ImplicitSafe a{}; DefaultedSafe b; UserSafe c; ExemptMember d;
  Field<int> e{};
  ImplicitUnsafe f; // expected-note {{in implicit destructor for 'ImplicitUnsafe' first required here}}
  DefaultedUnsafe *g = new DefaultedUnsafe{}; // expected-note {{in defaulted destructor for 'DefaultedUnsafe' first required here}}
  Field<Member> h; // expected-note {{in implicit destructor for 'Field<Member>' first required here}}
}

// A defaulted virtual function is safe to call when its definition is safe,
// but only if the call can't reach an override, which needn't be safe.
struct Assign {
  int n;
  virtual Assign& operator=(const Assign&) = default; // expected-note {{declared here without 'safe'}}
};
struct SafeAssign {
  int n;
  virtual SafeAssign& operator=(const SafeAssign&) safe = default;
};
struct FinalAssign final {
  int n;
  virtual FinalAssign& operator=(const FinalAssign&) = default;
};
template<typename T>
void assign(T^ to, T from) safe {
  *to = rel from; // expected-error {{calling 'operator=', which is not 'safe', is unsafe in a safe context}} \
                  // expected-note {{wrap the statement in an 'unsafe' block}}
}
template void assign(SafeAssign^, SafeAssign) safe;
template void assign(FinalAssign^, FinalAssign) safe;
template void assign(Assign^, Assign) safe; // expected-note {{in instantiation of function template specialization}}
