#include "shared.h"

#feature on safety

int second(Total& t) {
  int v = 3;
  t.add(v);
  return twice(v) + t.sum;
}
