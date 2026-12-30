#ifndef MIGRATE_SHARED_H
#define MIGRATE_SHARED_H

#feature on safety

struct Total {
  int sum = 0;
  void add(const int& x) { sum += x; }
};

inline int twice(const int& x) { return x + x; }

int first(const int* p, int n);
int second(Total& t);

#endif
