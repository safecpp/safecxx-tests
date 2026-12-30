// REQUIRES: safecxx
// As in Circle 226, relocation copies the object's bytes: it never calls a
// copy or move constructor, so a type whose move constructor is deleted,
// private or user-provided is relocated the same way, and so is an aggregate
// with such a member or base. The source's destructor doesn't run (its drop
// flag is cleared).
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -o - %s | FileCheck %s
// expected-no-diagnostics

#feature on safety

struct Movable {
  Movable();
  Movable(Movable&&);
  ~Movable();
};

struct NoMove {
  NoMove();
  NoMove(NoMove&&) = delete;
  ~NoMove();
};

class PrivateMove {
  PrivateMove(PrivateMove&&);
public:
  PrivateMove();
  ~PrivateMove();
};

struct HasNoMove {
  int x;
  NoMove m;
};
struct DerivesNoMove : NoMove {};

// CHECK-LABEL: define {{.*}}@_Z5movesv(
// CHECK-NOT: call void @_ZN7MovableC1EOS_(
// CHECK-NOT: call void @_ZN6NoMove
// CHECK: call void @llvm.memcpy
// CHECK: store i1 false, ptr %a.owned
// CHECK: ret void
void moves() {
  Movable a;
  Movable a2 = rel a;
  NoMove b;
  NoMove b2 = rel b;
  PrivateMove c;
  PrivateMove c2 = rel c;
  HasNoMove d{1};
  HasNoMove d2 = rel d;
  DerivesNoMove e;
  DerivesNoMove e2 = rel e;
}

template <typename T>
T relocate(T t) {
  return rel t;
}
template Movable relocate(Movable);
template NoMove relocate(NoMove);
