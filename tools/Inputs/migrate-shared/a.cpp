#include "shared.h"

#feature on safety

int first(const int* p, int n) {
  Total t;
  for (int i = 0; i < n; ++i)
    t.add(p[i]);
  return twice(t.sum);
}
