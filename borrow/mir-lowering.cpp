// MIR lowering (-fsafecxx-dump-mir): places, borrows, loads, calls,
// control flow, scope ends and destructors.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-dump-mir %s | FileCheck %s

#feature on safety

int read(const int^ p) safe;
void write(int^ p) safe;

// A borrow issues a loan with its own region; loads are copies into
// temporaries; a dereferenced borrow is projected from its own place
// ((*_2)), not copied first; an lvalue bound to a shared borrow parameter is
// an implicit '^const'.
// CHECK-LABEL: mir borrows
// CHECK:      let _1: int;  // x
// CHECK-NEXT: let _2: int ^ ['1];  // a
// CHECK:      StorageLive(_1);
// CHECK-NEXT: _1 = const 1;
// CHECK-NEXT: StorageLive(_2);
// CHECK-NEXT: _2 = ^'0 _1;
// CHECK-NEXT: (*_2) = const 2;
// CHECK-NEXT: StorageLive(_3);
// CHECK-NEXT: _3 = ^const'2 _1;
// CHECK-NEXT: _4 = copy (*_3);
// CHECK-NEXT: _5 = ^const'4 _1;
// CHECK-NEXT: _6 = call read(move _5);
// CHECK:      _7 = move _4 + move _6;
// CHECK-NEXT: StorageDead(_7);
// CHECK-NEXT: StorageDead(_3);
// CHECK-NEXT: StorageDead(_2);
// CHECK-NEXT: StorageDead(_1);
void borrows() safe {
  int x = 1;
  int^ a = ^x;
  *a = 2;
  const int^ b = ^const x;
  int y = *b + read(x);
}

struct Pair { int first; int second; };

// Field places through a borrow, a branch, and the return slot.
// CHECK-LABEL: mir fields
// CHECK:      let _1: Pair ^ ['0];  // param p
// CHECK:      _3 = ^'1 (*_1).first;
// CHECK-NEXT: _4 = copy _2;
// CHECK-NEXT: switch move _4 -> [bb2, bb3];
// CHECK:      bb2:
// CHECK-NEXT: (*_3) = const 3;
// CHECK:      _0 = copy (*_1).second;
// CHECK:      StorageDead(_1);
int fields(Pair^ p, bool c) safe {
  int^ f = ^p->first;
  if (c)
    *f = 3;
  return (*p).second;
}

struct Noisy { int v; ~Noisy(); };
int use(const Noisy^ n) safe;

// Destructors run before the end of storage; a borrowed temporary ends with
// its full expression.
// CHECK-LABEL: mir scopes
// CHECK:      _5 = call use(move _4);
// CHECK-NEXT: _2 = move _5;
// CHECK-NEXT: drop(_3);
// CHECK-NEXT: StorageDead(_3);
// CHECK-NEXT: StorageLive(_6);
// CHECK-NEXT: _6 = aggregate {const 3};
// CHECK-NEXT: _7 = ^const'2 _6;
// CHECK-NEXT: _8 = call use(move _7);
// CHECK-NEXT: _2 = copy _2 + move _8;
// CHECK-NEXT: drop(_6);
// CHECK-NEXT: StorageDead(_6);
// CHECK:      drop(_1);
// CHECK-NEXT: StorageDead(_1);
int scopes() {
  Noisy outer{1};
  int r = 0;
  {
    Noisy inner{2};
    r = use(inner);
  }
  r += use(^const Noisy{3});
  return r;
}

// Loops, array indexing and a conditional operator whose arms store into its
// result.
// CHECK-LABEL: mir loop
// CHECK:      bb2:
// CHECK:      switch move _7 -> [bb8, bb3];
// CHECK:      _12 = move _11;
// CHECK:      _12 = move _13;
// CHECK:      _0 = move _12;
// CHECK:      bb8:
// CHECK-NEXT: _14 = copy _4;
// CHECK-NEXT: _15 = copy _3[_14];
// CHECK:      bb9:
// CHECK-NEXT: _4 = ++(copy _4);
// CHECK-NEXT: goto -> bb2;
int loop(int n) safe {
  int sum = 0;
  int arr[4] = {1, 2, 3, 4};
  for (int i = 0; i < n; ++i)
    sum += arr[i];
  return n > 0 ? sum : -sum;
}

// Member initializers, 'this', and the object argument of member calls.
// CHECK-LABEL: mir Counter::Counter
// CHECK:      (*_1).n = copy _2;
// CHECK-LABEL: mir Counter::get
// CHECK:      let _1: const Counter *;  // param this
// CHECK:      _0 = copy (*_1).n;
// CHECK-LABEL: mir methods
// CHECK:      _1 = call Counter::Counter(const 1);
// CHECK-NEXT: _2 = &raw mut _1;
// CHECK-NEXT: call Counter::bump(move _2);
// CHECK-NEXT: _3 = &raw const _1;
// CHECK-NEXT: _0 = call Counter::get(move _3);
struct Counter {
  int n;
  Counter(int s) : n(s) {}
  void bump() { ++n; }
  int get() const { return n; }
};

int methods() {
  Counter c(1);
  mut c.bump();
  return c.get();
}

// Reading a mutable borrow reborrows its referent; a conversion to a shared
// borrow reborrows it shared.
// CHECK-LABEL: mir reborrows
// CHECK:      _2 = ^const'{{[0-9]+}} (*_1);
// CHECK:      ^'{{[0-9]+}} (*_1);
// CHECK:      call write(move
void reborrows(int^ a) safe {
  const int^ s = a;
  write(a);
}

// Definitions where the feature is off aren't lowered.
// CHECK-NOT: mir not_lowered
#feature off safety
void not_lowered() {}

