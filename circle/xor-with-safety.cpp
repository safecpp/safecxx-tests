// Binary ^ is still XOR when the safety feature is enabled.
// REQUIRES: circle
// RUN: %circle -c %s -o %t.o

#feature on safety

int main() {
  int x = 1;
  int y = x ^ 3;
  return y;
}
