// unsafe-block-fixits.cpp with its fix-its applied, and the two statements
// without one wrapped by hand.
#feature on safety

int legacy(int x);

int deref(int* p) safe {
  unsafe { int x = *p + *p; }
  unsafe { x = x + *p; }
  bool nonzero;
  unsafe { nonzero = *p != 0; }
  if (nonzero)
    unsafe { x = legacy(x); }
  unsafe { return legacy(x); }
}
