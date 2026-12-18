// Liveness, region inference and loans in scope (-fsafecxx-dump-regions),
// on the examples of the draft's "Scope and liveness" and "Lifetime
// constraints on called functions" sections.
// REQUIRES: safecxx
// The draft examples are borrow errors (borrow/borrow-check.cpp checks the
// diagnostics); only the dump is checked here.
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-dump-regions %s 2>/dev/null | FileCheck %s

#feature on safety

void f(int);

// ref (_1) is live from each store to its last use through *ref; the loan
// on x ends with the first f(*ref), while the loan on y is still in scope at
// StorageDead(y) (bb1[13]), the conflict borrow checking reports.
// CHECK-LABEL: regions scope_and_liveness
// CHECK:      live _1: {bb1[5], bb1[11-15]}
// CHECK:      '0: {bb1[5], bb1[11-15]}
// CHECK:      '1: {bb1[4-5], bb1[11-15]}
// CHECK:      '3: {bb1[5], bb1[10-15]}
// CHECK:      'static: universal
// CHECK-NEXT: '1 : '2 @ bb1[3]
// CHECK-NEXT: '2 : '0 @ bb1[4]
// CHECK:      '4 : '0 @ bb1[10]
// CHECK:      loan L0: ^'1 _2 at bb1[3], in scope at {bb1[4-5]}
// CHECK-NEXT: loan L1: ^'3 _5 at bb1[9], in scope at {bb1[10-13]}
void scope_and_liveness() {
  int^ ref;
  {
    int x = 1;
    ref = ^x;
    f(*ref);

    int y = 2;
    ref = ^y;
    f(*ref);
  }
  f(*ref);
}

// In a definition, each lifetime of the signature is a universal region
// holding every point and its own end marker; the regions of the return
// slot and parameters are equal to the universal region their type names.
// Returning x (/a) as /a brings in no other end marker.
// CHECK-LABEL: regions get_x
// CHECK:      universal '3: /static
// CHECK-NEXT: universal '4: /a
// CHECK-NEXT: universal '5: /b
// CHECK-NEXT: '0: universal {end(/a)}
// CHECK-NEXT: '1: universal {end(/a)}
// CHECK-NEXT: '2: universal {end(/b)}
// CHECK-NEXT: 'static: universal {end(/static), end(/a), end(/b)}
// CHECK:      '0 : '4 @ signature
// CHECK:      '1 : '0 @ bb1[0]
auto get_x/(a, b)(const int^/a x, const int^/b y) -> const int^/a {
  return x;
}
auto get_y/(a, b)(const int^/a x, const int^/b y) -> const int^/b {
  return y;
}

// Each call instantiates /a and /b as fresh regions ('13, '14 for get_x;
// '15, '16 for get_y). Arguments outlive them and the one the result names
// outlives the result. The loan on y passed to get_y lasts until ref2's
// last use, so it is in scope at StorageDead(y) (bb1[14]); the loan on y
// passed to get_x ends with the call.
// CHECK-LABEL: regions called_functions
// CHECK:      '3 : '13 @ bb1[8]
// CHECK-NEXT: '5 : '14 @ bb1[8]
// CHECK-NEXT: '13 : '6 @ bb1[8]
// CHECK-NEXT: '6 : '0 @ bb1[9]
// CHECK:      '8 : '15 @ bb1[12]
// CHECK-NEXT: '10 : '16 @ bb1[12]
// CHECK-NEXT: '16 : '11 @ bb1[12]
// CHECK-NEXT: '11 : '1 @ bb1[13]
// CHECK:      loan L0: ^const'2 _3 at bb1[6], in scope at {bb1[7-16]}
// CHECK-NEXT: loan L1: ^const'4 _4 at bb1[7], in scope at {bb1[8]}
// CHECK-NEXT: loan L2: ^const'7 _3 at bb1[10], in scope at {bb1[11-12]}
// CHECK-NEXT: loan L3: ^const'9 _4 at bb1[11], in scope at {bb1[12-14]}
void called_functions() {
  const int^ ref1;
  const int^ ref2;
  int x = 1;
  {
    int y = 2;
    ref1 = get_x(x, y);
    ref2 = get_y(x, y);
  }
  int val1 = *ref1;
  int val2 = *ref2;
}

// A loan used around a loop back edge stays in scope on every path to the
// use.
// CHECK-LABEL: regions loop
// CHECK:      loan L0: ^const'0 _2 at bb1[3], in scope at {bb1[4], bb2[0-1], bb5[0-2], bb6[0]}
void loop(bool c) {
  int x = 1;
  const int^ r = ^const x;
  while (c) {
    f(*r);
  }
}

// A reborrow through a borrow can't outlive it: '1 (the region of a)
// outlives '2 (the reborrow's loan).
// CHECK-LABEL: regions reborrow
// CHECK:      '1 : '2 @ bb1[5]
// CHECK-NEXT: '2 : '3 @ bb1[5]
// CHECK:      loan L0: ^'0 _1 at bb1[3], in scope at {bb1[4-6]}
// CHECK-NEXT: loan L1: ^'2 (*_2) at bb1[5], in scope at {bb1[6]}
void reborrow() {
  int x = 1;
  int^ a = ^x;
  int^ b = ^*a;
  *b = 2;
}

// A field's lifetime /a is the object's region for /a: reading v.p keeps
// the loan stored in v in scope.
class view/(a) { public: const int^/a p; };
// CHECK-LABEL: regions field
// CHECK:      '1 : '2 @ bb1[4]
// CHECK:      loan L0: ^const'0 _1 at bb1[2], in scope at {bb1[3-5]}
void field() {
  int x = 1;
  view v { ^const x };
  f(*v.p);
}
