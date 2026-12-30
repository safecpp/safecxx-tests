// Code without the safety feature, for tools/safecxx-progress.cpp: its
// functions are counted as "feature off".
inline int legacy_twice(int x) {
  return x * 2;
}

struct legacy_counter {
  int n = 0;
  void bump() {
    ++n;
  }
};

int legacy_declared(int x);
