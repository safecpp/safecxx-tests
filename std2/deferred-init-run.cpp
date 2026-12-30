// A local variable of a class without a default constructor may be declared
// without a value. It is destroyed only on the paths that gave it one, and
// the first assignment doesn't destroy anything.
// REQUIRES: safecxx-borrowck, safecxx-std2, asan, ubsan
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t | FileCheck %s
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t.asan && %t.asan | FileCheck %s
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.O2 && %t.O2 | FileCheck %s

#feature on safety
#include <std2.h>
#include <cstdio>

void note(int n, bool begins) safe { unsafe { std::printf("%s %d\n", begins ? "begin" : "end", n); } }
struct D { int n; explicit D(int k) safe : n(k) { note(k, true); } ~D() safe { note(n, false); } };

void branches(int k) safe {
  D d;
  if (k == 0) return;
  if (k == 1) d = D(10); else d = D(20);
  note(d.n, true);
}
void maybe(bool c) safe {
  D d;
  if (c) d = D(30);
}
void again() safe {
  D d;
  d = D(40);
  d = D(41);
}
void loop() safe {
  for (int i = 0; i < 2; ++i) {
    D d;
    if (i == 1) d = D(50);
  }
}
void moved_out() safe {
  D d;
  d = D(60);
  D e = rel d;
}

D returned(bool c) safe {
  D d;
  if (!c) return D(70);
  d = D(71);
  return d;
}
struct Two { D a; D b; };
void part(bool c) safe {
  Two t;
  if (c) {
    t = Two{D(80), D(81)};
    drp t.a;
  }
}
template <class T> void in_template(T v) safe {
  T t;
  t = rel v;
}
void in_lambda() safe {
  auto f = [](bool c) safe { D d; if (c) d = D(100); };
  f(false);
  f(true);
}

int main() safe {
  // CHECK: zero
  // CHECK-NEXT: begin 10
  // CHECK-NEXT: begin 10
  // CHECK-NEXT: end 10
  // CHECK-NEXT: begin 20
  // CHECK-NEXT: begin 20
  // CHECK-NEXT: end 20
  branches(0);
  unsafe { std::printf("zero\n"); }
  branches(1);
  branches(2);
  // CHECK-NEXT: begin 30
  // CHECK-NEXT: end 30
  maybe(false);
  maybe(true);
  // CHECK-NEXT: begin 40
  // CHECK-NEXT: begin 41
  // CHECK-NEXT: end 40
  // CHECK-NEXT: end 41
  again();
  // CHECK-NEXT: begin 50
  // CHECK-NEXT: end 50
  loop();
  // CHECK-NEXT: begin 60
  // CHECK-NEXT: end 60
  moved_out();
  // CHECK-NEXT: begin 70
  // CHECK-NEXT: begin 70
  // CHECK-NEXT: end 70
  // CHECK-NEXT: begin 71
  // CHECK-NEXT: begin 71
  // CHECK-NEXT: end 71
  { D r = returned(false); note(r.n, true); }
  { D r = returned(true); note(r.n, true); }
  // CHECK-NEXT: begin 80
  // CHECK-NEXT: begin 81
  // CHECK-NEXT: end 80
  // CHECK-NEXT: end 81
  part(false);
  part(true);
  // CHECK-NEXT: begin 90
  // CHECK-NEXT: end 90
  in_template(D(90));
  // CHECK-NEXT: begin 100
  // CHECK-NEXT: end 100
  in_lambda();
  // CHECK-NEXT: done
  unsafe { std::printf("done\n"); }
  return 0;
}
