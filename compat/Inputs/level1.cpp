// A "level 1" file: it uses only the safe, unsafe and mut annotations, through
// the macros in safecxx_compat.h, so it builds with the Safe C++ fork (which
// checks it) and with standard compilers (which ignore the annotations).

#include <safecxx_compat.h>
#if defined(__SAFE_CXX__)
#feature on safety
#endif

int add(int a, int b) noexcept SAFECXX_SAFE { return a + b; }

int first(const int *p) SAFECXX_SAFE {
  // Declared outside the unsafe block, which is a scope for other compilers.
  int v = 0;
  SAFECXX_UNSAFE { v = *p; }
  return v;
}

bool positive(const int *p) SAFECXX_SAFE {
  if (SAFECXX_UNSAFE *p > 0)
    return true;
  return false;
}

struct Counter {
  int n;
  explicit Counter(const int *src) SAFECXX_SAFE : SAFECXX_UNSAFE n(*src) {}
  int next() SAFECXX_SAFE { return add(n, 1); }
};

template <bool B> int maybe_safe(int x) SAFECXX_SAFE_IF(B) { return x; }

int use(const int *p) SAFECXX_SAFE {
  Counter c(p);
  return SAFECXX_MUT c.next() + first(p) + (positive(p) ? 1 : 0) + maybe_safe<true>(2);
}
