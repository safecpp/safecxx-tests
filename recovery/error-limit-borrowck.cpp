// When the error limit is reached the compiler stops instantiating templates,
// so a function that comes after it can hold expressions with no type. The
// borrow checker leaves such a function alone: this file used to stop the
// compiler with an internal error at the last constructor.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only -ferror-limit=20 %s 2>&1 | FileCheck %s
// CHECK: fatal error: too many errors emitted

#feature on safety
int not_safe(int);
int e1() safe { return not_safe(1); }
int e2() safe { return not_safe(2); }
int e3() safe { return not_safe(3); }
int e4() safe { return not_safe(4); }
int e5() safe { return not_safe(5); }
int e6() safe { return not_safe(6); }
int e7() safe { return not_safe(7); }
int e8() safe { return not_safe(8); }
int e9() safe { return not_safe(9); }
int e10() safe { return not_safe(10); }
int e11() safe { return not_safe(11); }
int e12() safe { return not_safe(12); }
int e13() safe { return not_safe(13); }
int e14() safe { return not_safe(14); }
int e15() safe { return not_safe(15); }
int e16() safe { return not_safe(16); }
int e17() safe { return not_safe(17); }
int e18() safe { return not_safe(18); }
int e19() safe { return not_safe(19); }
int e20() safe { return not_safe(20); }
int e21() safe { return not_safe(21); }
int e22() safe { return not_safe(22); }
int e23() safe { return not_safe(23); }
int e24() safe { return not_safe(24); }
int e25() safe { return not_safe(25); }

struct A;
template<class T> struct R { T value() const; };
R<A> parse(int x);
struct A {
  int v = 0;
  A(int x) safe : v(x) { }
  A(char s) safe : unsafe A(parse(s).value()) { }
};
